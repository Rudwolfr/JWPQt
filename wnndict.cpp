//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - WNN Kana-Kanji Conversion Dictionary           //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Implements the WNN dictionary loader and kana-to-kanji           //
//  conversion engine.  See jwp_conv.cpp in the original source.    //
//                                                                   //
//===================================================================//

#include "wnndict.h"
#include <QDebug>
#include <QFile>
#include <QStringDecoder>
#include <cstring>

//===================================================================
//
//  Constants from the original JWPce source (jwp_conv.h / jwp_conv.cpp)
//

#define SIZE_MAXKEY 20    // Maximum kana key length we will attempt
#define INDEXLEVEL   3    // Length of kana keys in the index file

// Key byte values for special kana (low byte of JIS code with 0x80 set)
#define BYTEKANA_TSU  0xC3   // small tsu (っ) JIS 0x2443 -> low 0x43 | 0x80
#define BYTEKANA_N    0xF3   // n (ん)        JIS 0x2473 -> low 0x73 | 0x80
#define BYTEKANA_WA   0xEF   // wa (わ)       JIS 0x246F -> low 0x6F | 0x80

//===================================================================
//
//  Godan verb ending table
//
//  Maps hiragana ending characters to their ASCII consonant.
//  Used to match verb conjugation patterns in the WNN dictionary.
//
//  Original: struct godan godans[] in jwp_conv.cpp
//

struct GodanEntry {
  ushort kanaUnicode;  // Unicode hiragana
  char   ascii;        // ASCII consonant
};

static const GodanEntry s_godans[] = {
  { 0x3046, 'u' },  // う
  { 0x304F, 'k' },  // く
  { 0x3050, 'g' },  // ぐ
  { 0x3059, 's' },  // す
  { 0x3064, 't' },  // つ (full-size)
  { 0x306C, 'n' },  // ぬ
  { 0x3076, 'b' },  // ぶ
  { 0x3080, 'm' },  // む
  { 0x308B, 'r' },  // る
};
static const int NUM_GODANS = sizeof(s_godans) / sizeof(s_godans[0]);

//===================================================================
//
//  Romaji table for kana->ASCII conversion
//
//  Maps the low byte of JIS hiragana to ASCII romaji consonant.
//  Used for verb ending detection.  This mirrors the direct_kana
//  table and kana_to_ascii() from jwp_inpt.cpp.
//

// JIS hiragana layout: row 0x24, columns 0x21..0x73
// direct_kana[i] corresponds to JIS code 0x2400 + (i + 0x21)
// We need the first ASCII character of each kana's romaji
static const char s_kanaToRomaji[] = {
  // 0x21-0x2A: +a, a, +i, i, +u, u, +e, e, +o, o
  'a','a','i','i','u','u','e','e','o','o',
  // 0x2B-0x34: ka, ga, ki, gi, ku, gu, ke, ge, ko, go
  'k','g','k','g','k','g','k','g','k','g',
  // 0x35-0x3E: sa, za, si, zi, su, zu, se, ze, so, zo
  's','z','s','z','s','z','s','z','s','z',
  // 0x3F-0x48: ta, da, ti, di, +tu, tu, du, te, de, to
  't','d','t','d','t','t','d','t','d','t',
  // 0x49-0x52: do, na, ni, nu, ne, no, ha, ba, pa, hi
  'd','n','n','n','n','n','h','b','p','h',
  // 0x53-0x5C: bi, pi, hu, bu, pu, he, be, pe, ho, bo
  'b','p','h','b','p','h','b','p','h','b',
  // 0x5D-0x66: po, ma, mi, mu, me, mo, +ya, ya, +yu, yu
  'p','m','m','m','m','m','y','y','y','y',
  // 0x67-0x70: +yo, yo, ra, ri, ru, re, ro, +wa, wa, wi
  'y','y','r','r','r','r','r','w','w','w',
  // 0x71-0x73: we, wo, n'
  'w','w','n',
};
static const int KANA_ROMAJI_BASE = 0x21;
static const int KANA_ROMAJI_SIZE = sizeof(s_kanaToRomaji);

//===================================================================
//
//  Constructor / Destructor
//

WnnDictionary::WnnDictionary()
    : m_index(nullptr), m_indexCount(0), m_loaded(false) {}

WnnDictionary::~WnnDictionary() {
  delete[] m_index;
}

//===================================================================
//
//  File Loading
//

/**
 * @brief Load WNN dictionary data and index files into memory
 *
 * Both files are small enough to load entirely into RAM:
 *   wnn.dat ~312 KB, wnn.dix ~116 KB
 */
bool WnnDictionary::loadFromFiles(const QString &datPath,
                                   const QString &dixPath) {
  // --- Load data file (wnn.dat) ---
  QFile datFile(datPath);
  if (!datFile.open(QIODevice::ReadOnly)) {
    qWarning() << "WnnDictionary: cannot open data file" << datPath;
    return false;
  }
  m_data = datFile.readAll();
  datFile.close();

  if (m_data.isEmpty()) {
    qWarning() << "WnnDictionary: data file is empty" << datPath;
    return false;
  }

  // --- Load index file (wnn.dix) ---
  QFile dixFile(dixPath);
  if (!dixFile.open(QIODevice::ReadOnly)) {
    qWarning() << "WnnDictionary: cannot open index file" << dixPath;
    m_data.clear();
    return false;
  }
  QByteArray indexData = dixFile.readAll();
  dixFile.close();

  if (indexData.isEmpty()) {
    qWarning() << "WnnDictionary: index file is empty" << dixPath;
    m_data.clear();
    return false;
  }

  // Parse index entries
  // Each entry: key[4] + offset(4 bytes, little-endian) = 8 bytes total
  int entrySize = sizeof(WnnIndex);
  m_indexCount = indexData.size() / entrySize;

  if (m_indexCount <= 0) {
    qWarning() << "WnnDictionary: no index entries found";
    m_data.clear();
    return false;
  }

  delete[] m_index;
  m_index = new WnnIndex[m_indexCount];

  // Copy raw index data — the struct layout matches the file format
  // (4 bytes key + 4 bytes offset, both in the original's native format)
  const unsigned char *raw =
      reinterpret_cast<const unsigned char *>(indexData.constData());

  for (int i = 0; i < m_indexCount; i++) {
    const unsigned char *entry = raw + i * entrySize;
    // Copy key bytes
    m_index[i].key[0] = entry[0];
    m_index[i].key[1] = entry[1];
    m_index[i].key[2] = entry[2];
    m_index[i].key[3] = entry[3];
    // Read offset as 32-bit little-endian
    m_index[i].offset = static_cast<qint32>(
        entry[4] | (entry[5] << 8) | (entry[6] << 16) | (entry[7] << 24));
  }

  m_loaded = true;
  qDebug() << "WnnDictionary: loaded" << m_indexCount << "index entries,"
           << m_data.size() << "bytes of data";
  return true;
}

//===================================================================
//
//  Key Conversion
//

/**
 * @brief Convert Unicode hiragana string to WNN compressed key
 *
 * The WNN key format stores each kana as:
 *   (Unicode - 0x3041 + 0x21) | 0x80
 *
 * This maps each hiragana character to its JIS X 0208 low byte
 * with the high bit set, matching the original JWPce encoding.
 */
QByteArray WnnDictionary::kanaToKey(const QString &kana) const {
  QByteArray key;
  key.reserve(kana.length() + 1);

  for (int i = 0; i < kana.length(); i++) {
    ushort u = kana[i].unicode();

    // Hiragana range: U+3041 (ぁ) .. U+3093 (ん)
    if (u >= 0x3041 && u <= 0x3093) {
      unsigned char jisLow = static_cast<unsigned char>((u - 0x3041) + 0x21);
      key.append(static_cast<char>(jisLow | 0x80));
    }
    // Katakana: convert to hiragana equivalent
    else if (u >= 0x30A1 && u <= 0x30F3) {
      ushort hiragana = u - 0x0060;
      unsigned char jisLow =
          static_cast<unsigned char>((hiragana - 0x3041) + 0x21);
      key.append(static_cast<char>(jisLow | 0x80));
    } else {
      // Not a valid kana character
      qDebug() << "WnnDictionary::kanaToKey: invalid character"
               << QString("U+%1").arg(u, 4, 16, QChar('0'));
      return QByteArray();
    }
  }

  // Null-terminate
  key.append('\0');
  return key;
}

/**
 * @brief Get ASCII consonant for a hiragana character's godan ending
 *
 * Returns the romaji consonant that begins the syllable row.
 * Used for verb conjugation matching.
 */
char WnnDictionary::kanaToAsciiEnding(QChar ch) const {
  ushort u = ch.unicode();

  // Check godan table first (most common verb endings)
  for (int i = 0; i < NUM_GODANS; i++) {
    if (s_godans[i].kanaUnicode == u) {
      return s_godans[i].ascii;
    }
  }

  // Fall back to general romaji table
  if (u >= 0x3041 && u <= 0x3093) {
    int jisLow = (u - 0x3041) + 0x21;
    int idx = jisLow - KANA_ROMAJI_BASE;
    if (idx >= 0 && idx < KANA_ROMAJI_SIZE) {
      return s_kanaToRomaji[idx];
    }
  }

  return 0;
}

//===================================================================
//
//  Index Search
//

/**
 * @brief Compare key against index entry at position id
 *
 * Compares up to INDEXLEVEL (3) bytes of the key.
 * Mirrors JWP_conv::index_compare() from the original.
 */
int WnnDictionary::indexCompare(const unsigned char *key, int id) const {
  for (int i = 0; i < INDEXLEVEL; i++) {
    if (key[i] != m_index[id].key[i]) {
      return static_cast<int>(key[i]) - static_cast<int>(m_index[id].key[i]);
    }
    if (!key[i]) return 0;  // Both keys ended
  }
  return 0;
}

/**
 * @brief Binary search the index for the closest matching key
 *
 * Returns the index position of the best match.
 * Mirrors JWP_conv::binary_search() from the original.
 */
int WnnDictionary::binarySearch(const unsigned char *key) const {
  if (m_indexCount <= 0) return -1;

  int top = 0;
  int bottom = m_indexCount - 1;

  while (true) {
    int middle = (top + bottom) / 2;
    int diff = indexCompare(key, middle);

    if (!diff) return middle;

    if (top >= bottom - 1) {
      if (!indexCompare(key, bottom)) return bottom;
      break;
    }

    if (diff > 0) {
      top = middle;
    } else {
      bottom = middle;
    }
  }

  return top;
}

//===================================================================
//
//  Dictionary Data Search
//

/**
 * @brief Compare a dictionary key against a search key
 *
 * The dictionary key is terminated by a byte <= 0x7F (the ending code).
 * The search key is null-terminated.
 *
 * Mirrors cmp_key() from the original jwp_conv.cpp.
 */
int WnnDictionary::compareKeys(const unsigned char *dictKey,
                                const unsigned char *searchKey,
                                bool hasEnding) {
  const unsigned char *p1 = dictKey;
  const unsigned char *p2 = searchKey;

  // Advance while bytes match
  for (; *p1 == *p2; p1++, p2++)
    ;

  // Check for end-of-key match conditions
  if ((*p1 <= 0x7F) && !*p2 && (hasEnding || (*p1 == '*'))) {
    return 0;
  }

  return static_cast<int>(*p1) - static_cast<int>(*p2);
}

/**
 * @brief Test if dictKey is a prefix of searchKey
 *
 * Used to detect that adding more kana could produce valid conversions.
 * Mirrors test_nkey() from the original.
 */
bool WnnDictionary::isKeyPrefix(const unsigned char *dictKey,
                                 const unsigned char *searchKey) {
  while (*searchKey && (*dictKey == *searchKey)) {
    dictKey++;
    searchKey++;
  }
  return !*searchKey;
}

/**
 * @brief Test whether a dictionary ending matches a user verb ending
 *
 * Handles all verb conjugation types from the original JWPce:
 *   '*' — no ending (exact match only)
 *   '1' — ichidan verb (all endings accepted)
 *   'i' — i-adjective (all endings accepted)
 *   'k','g' — godan with -i ending
 *   'u'     — godan with -e, -o, -wa, -tsu endings
 *   'r','d' — godan with -tsu ending
 *   'b','m','p','f' — godan with -n ending
 *
 * Mirrors test_endings() from the original jwp_conv.cpp.
 *
 * @param dictEnding Ending code from dictionary entry
 * @param userEnding ASCII consonant from user's last kana
 * @param lastKana   The actual last kana character (Unicode)
 */
bool WnnDictionary::testEndings(char dictEnding, char userEnding,
                                 QChar lastKana) {
  if (dictEnding == '1') return true;   // Ichidan verb — all endings match
  if (dictEnding == 'i') return true;   // i-adjective — all endings match
  if (dictEnding == userEnding) return true;  // Same consonant

  // Convert lastKana to its WNN key byte for special checks
  ushort u = lastKana.unicode();
  unsigned char kanaByte = 0;
  if (u >= 0x3041 && u <= 0x3093) {
    kanaByte = static_cast<unsigned char>((u - 0x3041) + 0x21);
  }

  switch (dictEnding) {
    case 'u':   // u-ending godan: accepts e, i, o, tsu, wa
      if ((userEnding == 'e') || (userEnding == 'o') ||
          (kanaByte == (BYTEKANA_WA & 0x7F)) ||
          (kanaByte == (BYTEKANA_TSU & 0x7F))) {
        return true;
      }
      // Fall through to k/g check
      [[fallthrough]];
    case 'k':
    case 'g':   // k/g-ending godan: accepts i
      if (userEnding == 'i') return true;
      break;
    case 'r':
    case 'd':   // r/d-ending godan: accepts tsu
      if (kanaByte == (BYTEKANA_TSU & 0x7F)) return true;
      break;
    case 'f':
    case 'b':
    case 'p':
    case 'm':   // b/m/p/f-ending godan: accepts n
      if (kanaByte == (BYTEKANA_N & 0x7F)) return true;
      break;
    default:
      break;
  }

  return false;
}

/**
 * @brief Decode two WNN data bytes into a Unicode character
 *
 * WNN stores kanji as EUC-JP bytes (JIS + 0x80 on each byte).
 * We use QStringDecoder to convert from EUC-JP to Unicode.
 */
QChar WnnDictionary::decodeWnnKanji(unsigned char hi, unsigned char lo) const {
  // The bytes are already in EUC-JP format (high bit set)
  char eucBytes[2] = {static_cast<char>(hi), static_cast<char>(lo)};
  QStringDecoder decoder("EUC-JP");

  if (decoder.isValid()) {
    QString decoded = decoder(QByteArray(eucBytes, 2));
    if (!decoded.isEmpty()) {
      return decoded[0];
    }
  }

  // Fallback: strip 0x80 and try to construct JIS code
  // JIS = ((hi & 0x7F) << 8) | (lo & 0x7F)
  // This won't give Unicode but is a last resort
  return QChar(((hi & 0x7F) << 8) | (lo & 0x7F));
}

/**
 * @brief Search dictionary data from a given offset
 *
 * Scans lines in the data buffer. Each line has the format:
 *   <key bytes (>0x7F)><ending char><kanji data>\n
 *
 * The kanji data consists of 2-byte EUC-JP characters separated by '/'.
 *
 * Mirrors JWP_conv::search_dict() from the original.
 */
void WnnDictionary::searchDict(const unsigned char *key, QChar endKana,
                                int startOffset, bool sorted,
                                QVector<DictionaryEntry> &candidates,
                                bool &isMore) const {
  const unsigned char *data =
      reinterpret_cast<const unsigned char *>(m_data.constData());
  int dataSize = m_data.size();

  // Determine ending parameters
  char userEnding = '*';
  if (!endKana.isNull() && endKana.unicode() != 0) {
    userEnding = kanaToAsciiEnding(endKana);
    if (!userEnding) return;  // Invalid ending kana
  }

  // Scan lines starting from offset
  int pos = startOffset;
  while (pos < dataSize) {
    // Find start of key
    const unsigned char *lineKey = data + pos;

    // Advance past key bytes (all have high bit set, > 0x7F)
    int keyEnd = pos;
    while (keyEnd < dataSize && data[keyEnd] > 0x7F) {
      keyEnd++;
    }

    if (keyEnd >= dataSize) break;

    // The byte after the key is the ending code
    char dictEnding = static_cast<char>(data[keyEnd]);
    int convertStart = keyEnd + 1;

    // Find end of line
    int lineEnd = convertStart;
    while (lineEnd < dataSize && data[lineEnd] != '\n') {
      lineEnd++;
    }

    // Compare keys
    bool hasEnding = !endKana.isNull() && endKana.unicode() != 0;
    int diff = compareKeys(lineKey, key, hasEnding);

    if (diff > 0) {
      // Dictionary key is past our search key
      if (isKeyPrefix(lineKey, key)) {
        isMore = true;  // Adding more kana could produce matches
      }
      if (sorted) break;  // Sorted dict — no more matches possible
      pos = lineEnd + 1;
      continue;
    }

    if (diff < 0) {
      // Dictionary key is before our search key
      pos = lineEnd + 1;
      continue;
    }

    // Keys match — check ending
    if (!hasEnding && dictEnding != '*') {
      // We want exact match only but this entry has a verb ending
      // Still check it as an exact match works for '*' entries
      pos = lineEnd + 1;
      continue;
    }

    if (hasEnding && !testEndings(dictEnding, userEnding, endKana)) {
      pos = lineEnd + 1;
      continue;
    }

    // --- Extract kanji candidates from this line ---
    // The convert data is a sequence of 2-byte EUC-JP chars separated by '/'
    QString currentKanji;
    int i = convertStart;

    while (i < lineEnd) {
      if (data[i] & 0x80) {
        // Two-byte EUC-JP character
        if (i + 1 < lineEnd) {
          QChar ch = decodeWnnKanji(data[i], data[i + 1]);
          currentKanji.append(ch);
          i += 2;
        } else {
          break;
        }
      } else if (data[i] == '/') {
        // Separator between candidates
        if (hasEnding && !currentKanji.isEmpty()) {
          // Append the ending kana to the candidate
          currentKanji.append(endKana);
        }
        if (!currentKanji.isEmpty()) {
          DictionaryEntry entry;
          entry.kanji = currentKanji;
          entry.reading = "";  // Will be filled by lookup()
          entry.meaning = "";
          entry.frequency = candidates.size();
          candidates.append(entry);
          currentKanji.clear();
        }
        i++;
      } else {
        // ASCII character in conversion data (rare)
        i++;
      }
    }

    // Don't forget the last candidate on the line
    if (hasEnding && !currentKanji.isEmpty()) {
      currentKanji.append(endKana);
    }
    if (!currentKanji.isEmpty()) {
      DictionaryEntry entry;
      entry.kanji = currentKanji;
      entry.reading = "";
      entry.meaning = "";
      entry.frequency = candidates.size();
      candidates.append(entry);
    }

    // Move to next line
    pos = lineEnd + 1;
  }
}

/**
 * @brief Remove duplicate kanji candidates
 *
 * Mirrors JWP_conv::filter() from the original.
 */
void WnnDictionary::filterDuplicates(
    QVector<DictionaryEntry> &candidates) const {
  for (int i = candidates.size() - 1; i >= 1; i--) {
    for (int j = 0; j < i; j++) {
      if (candidates[j].kanji == candidates[i].kanji) {
        candidates.removeAt(i);
        break;
      }
    }
  }
}

//===================================================================
//
//  Public Lookup Interface
//

/**
 * @brief Look up kanji candidates for a kana reading
 *
 * This is the main entry point for kana-to-kanji conversion.
 * It performs two searches:
 *   1. Fixed ending — exact key match (entries with '*' ending)
 *   2. Variable ending — key minus last kana, with verb ending matching
 *
 * The original kana string is always appended as the last candidate.
 *
 * Mirrors JWP_conv::convert() from the original jwp_conv.cpp.
 */
QVector<DictionaryEntry> WnnDictionary::lookup(const QString &kana) {
  QVector<DictionaryEntry> candidates;

  if (!m_loaded || kana.isEmpty()) {
    return candidates;
  }

  if (kana.length() >= SIZE_MAXKEY) {
    return candidates;  // Key too long
  }

  // Convert kana to compressed key
  QByteArray keyBytes = kanaToKey(kana);
  if (keyBytes.isEmpty()) {
    return candidates;  // Invalid kana
  }

  const unsigned char *key =
      reinterpret_cast<const unsigned char *>(keyBytes.constData());
  bool isMore = false;

  // --- Search 1: Fixed ending (exact key match) ---
  int idx = binarySearch(key);
  if (idx >= 0 && idx < m_indexCount) {
    searchDict(key, QChar(0), m_index[idx].offset, true, candidates, isMore);
  }

  // --- Search 2: Variable ending (verb conjugation) ---
  if (kana.length() > 1) {
    // Make a shorter key without the last kana
    QByteArray shortKeyBytes = kanaToKey(kana.left(kana.length() - 1));
    if (!shortKeyBytes.isEmpty()) {
      const unsigned char *shortKey =
          reinterpret_cast<const unsigned char *>(shortKeyBytes.constData());
      QChar lastKana = kana[kana.length() - 1];

      int idx2 = binarySearch(shortKey);
      if (idx2 >= 0 && idx2 < m_indexCount) {
        searchDict(shortKey, lastKana, m_index[idx2].offset, true, candidates,
                   isMore);
      }
    }
  }

  if (candidates.isEmpty()) {
    return candidates;  // No matches
  }

  // Fill in the reading field for all candidates
  for (int i = 0; i < candidates.size(); i++) {
    candidates[i].reading = kana;
  }

  // Append the original kana as the last candidate
  // (so the user can always choose "no conversion")
  DictionaryEntry kanaEntry;
  kanaEntry.kanji = kana;
  kanaEntry.reading = kana;
  kanaEntry.meaning = "(kana)";
  kanaEntry.frequency = candidates.size();
  candidates.append(kanaEntry);

  // Remove duplicates
  filterDuplicates(candidates);

  return candidates;
}
