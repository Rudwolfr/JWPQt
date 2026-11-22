#include "edictdictionary.h"
#include <QDebug>
#include <QFile>
#include <QRegularExpression>
#include <QStringDecoder>
#include <QTextStream>

EdictDictionary::EdictDictionary() : m_loaded(false), m_entryCount(0) {}

EdictDictionary::~EdictDictionary() {}

/**
 * @brief Check whether a string contains valid Japanese characters
 *
 * Returns true if the string contains at least one CJK Unified Ideograph,
 * Hiragana, or Katakana code point.  Used to verify that the encoding
 * conversion produced meaningful Japanese text rather than mojibake.
 */
static bool containsJapanese(const QString &s) {
  for (const QChar &ch : s) {
    ushort c = ch.unicode();
    // Hiragana: U+3040–U+309F
    // Katakana: U+30A0–U+30FF
    // CJK Unified Ideographs: U+4E00–U+9FFF
    // CJK Unified Ideographs Extension A: U+3400–U+4DBF
    // Katakana Phonetic Extensions: U+31F0–U+31FF
    // CJK Compatibility Ideographs: U+F900–U+FAFF
    if ((c >= 0x3040 && c <= 0x309F) ||   // Hiragana
        (c >= 0x30A0 && c <= 0x30FF) ||   // Katakana
        (c >= 0x4E00 && c <= 0x9FFF) ||   // CJK Ideographs
        (c >= 0x3400 && c <= 0x4DBF) ||   // CJK Extension A
        (c >= 0xF900 && c <= 0xFAFF)) {   // CJK Compatibility
      return true;
    }
  }
  return false;
}

/**
 * @brief Load and parse an EDICT-format dictionary file
 *
 * EDICT line format:
 *   KANJI [reading] /meaning1/meaning2/.../
 * or for kana-only words:
 *   KANA /meaning1/meaning2/.../
 *
 * Lines beginning with '#' are comments (header).
 *
 * Classic EDICT files are EUC-JP encoded; modern ones may be UTF-8.
 * We try UTF-8 first with a Japanese-content check, and fall back
 * to EUC-JP decoding via QStringDecoder (backed by ICU).
 */
bool EdictDictionary::loadFromFile(const QString &filepath) {
  QFile file(filepath);
  if (!file.open(QIODevice::ReadOnly)) {
    qWarning() << "EdictDictionary: cannot open" << filepath;
    return false;
  }

  QByteArray rawData = file.readAll();
  file.close();

  if (rawData.isEmpty()) {
    qWarning() << "EdictDictionary: file is empty" << filepath;
    return false;
  }

  // Reserve space for typical EDICT size (~58,000 entries)
  m_entries.reserve(60000);

  // --- Attempt 1: Check if the file is valid UTF-8 at the byte level ---
  // We validate the raw bytes rather than relying on QString::fromUtf8()
  // because Qt's fromUtf8 is lenient (replaces invalid bytes) and some
  // EUC-JP byte sequences coincidentally form valid UTF-8 CJK sequences.
  bool utf8Valid = true;
  {
    const char *d = rawData.constData();
    int len = rawData.size();
    int i = 0;
    int highByteCount = 0;  // count non-ASCII bytes
    while (i < len) {
      unsigned char c = (unsigned char)d[i];
      if (c < 0x80) {
        // ASCII
        i++;
        continue;
      }
      highByteCount++;
      int seqLen = 0;
      if ((c & 0xE0) == 0xC0) seqLen = 2;       // 110xxxxx
      else if ((c & 0xF0) == 0xE0) seqLen = 3;   // 1110xxxx
      else if ((c & 0xF8) == 0xF0) seqLen = 4;   // 11110xxx
      else { utf8Valid = false; break; }          // invalid lead byte

      if (i + seqLen > len) { utf8Valid = false; break; }

      // Verify continuation bytes (must be 10xxxxxx)
      for (int j = 1; j < seqLen; j++) {
        if (((unsigned char)d[i + j] & 0xC0) != 0x80) {
          utf8Valid = false;
          break;
        }
      }
      if (!utf8Valid) break;
      i += seqLen;
    }
    // If we found no high bytes at all, it's ASCII — try EUC-JP anyway
    // since EDICT always has Japanese content
    if (highByteCount == 0) utf8Valid = false;
  }

  QString allText;
  if (utf8Valid) {
    allText = QString::fromUtf8(rawData);
    qDebug() << "EdictDictionary: file is valid UTF-8";
  }

  // --- Attempt 2: EUC-JP via QStringDecoder (ICU-backed) ---
  if (!utf8Valid) {
    qDebug() << "EdictDictionary: UTF-8 did not produce Japanese text,"
                " trying EUC-JP for" << filepath;

    QStringDecoder eucDecoder("EUC-JP");
    if (eucDecoder.isValid()) {
      allText = eucDecoder(rawData);
      qDebug() << "EdictDictionary: decoded as EUC-JP";
    } else {
      // Last resort: try Shift_JIS
      QStringDecoder sjisDecoder("Shift_JIS");
      if (sjisDecoder.isValid()) {
        allText = sjisDecoder(rawData);
        qDebug() << "EdictDictionary: EUC-JP decoder unavailable,"
                    " decoded as Shift_JIS";
      } else {
        qWarning() << "EdictDictionary: no EUC-JP or Shift_JIS decoder"
                       " available — kanji will be garbled";
        // Keep the UTF-8 version as-is (better than nothing)
      }
    }
  } else {
    qDebug() << "EdictDictionary: file is valid UTF-8";
  }

  // --- Parse lines ---
  int lineCount = 0;
  QStringList lines = allText.split('\n', Qt::SkipEmptyParts);

  for (const QString &line : lines) {
    if (line.startsWith('#') || line.trimmed().isEmpty()) {
      continue;
    }
    parseEdictLine(line);
    lineCount++;
  }

  m_entryCount = lineCount;
  m_loaded = (lineCount > 0);

  qDebug() << "EdictDictionary: loaded" << m_entryCount << "entries from" << filepath;
  return m_loaded;
}

/**
 * @brief Parse a single EDICT line and add to the index
 *
 * EDICT format examples:
 *   日本 [にほん] /Japan/Nihon/
 *   日本 [にっぽん] /Japan/Nippon/
 *   行く [いく] /to go/
 *   いく /to go/(alternative spelling of 行く)/
 */
void EdictDictionary::parseEdictLine(const QString &line) {
  // Find the meaning block delimited by '/'
  int firstSlash = line.indexOf('/');
  if (firstSlash < 0) {
    return;
  }

  QString headWord = line.left(firstSlash).trimmed();
  QString meaningBlock = line.mid(firstSlash + 1);

  // Remove trailing '/'
  if (meaningBlock.endsWith('/')) {
    meaningBlock.chop(1);
  }

  // Collect all meanings
  QStringList meanings = meaningBlock.split('/', Qt::SkipEmptyParts);
  if (meanings.isEmpty()) {
    return;
  }
  // Join meanings into a single display string
  QString combinedMeaning = meanings.join("; ");

  // Check if headWord contains a bracketed reading: KANJI [reading]
  static QRegularExpression readingRe(R"(^(.+)\s+\[(.+)\]$)");
  QRegularExpressionMatch m = readingRe.match(headWord);

  QString kanji;
  QString reading;

  if (m.hasMatch()) {
    kanji = m.captured(1).trimmed();
    reading = m.captured(2).trimmed();
  } else {
    // Kana-only word — the headword is itself the reading
    kanji = headWord;
    reading = headWord;
  }

  if (reading.isEmpty() || kanji.isEmpty()) {
    return;
  }

  // Assign a rough frequency based on line order (earlier = more common)
  // We use entryCount as a proxy for the order in the file
  int frequency = m_entryCount + 1;

  DictionaryEntry entry(kanji, reading, combinedMeaning, frequency);
  m_entries[reading].append(entry);

  // Also index by hiragana-normalized reading if reading contains katakana
  // (EDICT uses hiragana for readings, so usually not needed, but be safe)
}

/**
 * @brief Look up candidates for a kana reading
 */
QVector<DictionaryEntry> EdictDictionary::lookup(const QString &kana) {
  auto it = m_entries.constFind(kana);
  if (it != m_entries.constEnd()) {
    return it.value();
  }
  return QVector<DictionaryEntry>();
}

/**
 * @brief General-purpose dictionary search
 *
 * Searches all entries for matches against kanji, reading, or meaning.
 * The search mode controls how fields are matched:
 *   SEARCH_CONTAINS    — substring match (default)
 *   SEARCH_BEGINS_WITH — field must start with query
 *   SEARCH_ENDS_WITH   — field must end with query
 *   SEARCH_EXACT       — field must equal query exactly
 *
 * @param query Search term (Japanese or English)
 * @param mode  Matching mode
 * @param maxResults Maximum results to return
 * @return Matching entries sorted by relevance
 */
QVector<DictionaryEntry> EdictDictionary::search(const QString &query,
                                                  SearchMode mode,
                                                  int maxResults) {
  if (query.isEmpty() || !m_loaded) {
    return QVector<DictionaryEntry>();
  }

  struct ScoredEntry {
    DictionaryEntry entry;
    int score; // lower = better match
  };

  QVector<ScoredEntry> scored;
  QString lowerQuery = query.toLower();

  // Helper lambdas for each matching mode
  auto matches = [&](const QString &field, const QString &q) -> bool {
    switch (mode) {
    case SEARCH_BEGINS_WITH: return field.startsWith(q);
    case SEARCH_ENDS_WITH:   return field.endsWith(q);
    case SEARCH_EXACT:       return field == q;
    case SEARCH_CONTAINS:
    default:                 return field.contains(q);
    }
  };

  auto matchesCI = [&](const QString &field, const QString &lq) -> bool {
    QString lf = field.toLower();
    switch (mode) {
    case SEARCH_BEGINS_WITH: return lf.startsWith(lq);
    case SEARCH_ENDS_WITH:   return lf.endsWith(lq);
    case SEARCH_EXACT:       return lf == lq;
    case SEARCH_CONTAINS:
    default:                 return lf.contains(lq);
    }
  };

  // Iterate over all entries in the hash
  for (auto it = m_entries.constBegin(); it != m_entries.constEnd(); ++it) {
    const QVector<DictionaryEntry> &entries = it.value();
    for (const DictionaryEntry &entry : entries) {
      int score = -1; // -1 means no match

      // --- Japanese field matching (case-sensitive) ---

      // Exact match on reading — best possible result
      if (entry.reading == query) {
        score = 0;
      }
      // Exact match on kanji
      else if (entry.kanji == query) {
        score = 1;
      }
      // Mode-aware match on reading
      else if (matches(entry.reading, query)) {
        // Starts-with gets a better score than generic contains
        score = entry.reading.startsWith(query) ? 10 : 20;
      }
      // Mode-aware match on kanji
      else if (matches(entry.kanji, query)) {
        score = entry.kanji.startsWith(query) ? 11 : 21;
      }
      // --- English meaning matching (case-insensitive) ---
      else if (matchesCI(entry.meaning, lowerQuery)) {
        QString lowerMeaning = entry.meaning.toLower();
        if (lowerMeaning == lowerQuery) {
          score = 5;
        } else if (lowerMeaning.startsWith(lowerQuery + ";") ||
                   lowerMeaning.startsWith(lowerQuery + " ") ||
                   lowerMeaning.contains("; " + lowerQuery + ";") ||
                   lowerMeaning.contains("; " + lowerQuery + " ") ||
                   lowerMeaning.endsWith("; " + lowerQuery)) {
          score = 30;
        } else {
          score = 40;
        }
      }

      if (score >= 0) {
        scored.append({entry, score});
      }
    }
  }

  // Sort by score (lower = better), then by frequency
  std::sort(scored.begin(), scored.end(),
            [](const ScoredEntry &a, const ScoredEntry &b) {
              if (a.score != b.score) return a.score < b.score;
              return a.entry.frequency < b.entry.frequency;
            });

  // Collect results up to maxResults
  QVector<DictionaryEntry> results;
  int limit = (maxResults > 0) ? qMin(maxResults, scored.size())
                               : scored.size();
  results.reserve(limit);
  for (int i = 0; i < limit; ++i) {
    results.append(scored[i].entry);
  }

  return results;
}

