//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Information Data Parser                  //
//                                                                   //
//  Reads the kanjinfo.dat binary database originally created for   //
//  JWPce/JWPxp.  Ported from jwp_info.cpp by Glenn Rosenthal.     //
//                                                                   //
//===================================================================//

#include "kanjinfodata.h"
#include <QDebug>
#include <QFile>
#include <QStringConverter>

//===================================================================
//  Magic number for kanjinfo.dat file validation
//===================================================================
static const quint32 KINFO_MAGIC = 0x34A5B4D4;

//===================================================================
//  JIS X 0208 to Unicode mapping table
//
//  This table maps JIS row-cell indices to Unicode code points.
//  Built from the standard JIS X 0208-1990 mapping.
//  We only need the kanji range (rows 0x30-0x74), but we include
//  the full table to support kana and symbol display too.
//===================================================================

// Forward-declare helper to build the reverse mapping
static QHash<ushort, quint16> buildJisToUnicodeMap();
static QHash<ushort, quint16> s_jisToUnicode;
static bool s_mapInitialized = false;

//===================================================================
//  KanjiInfoRecord
//===================================================================

KanjiInfoRecord::KanjiInfoRecord() {
  clear();
}

void KanjiInfoRecord::clear() {
  valid = false;
  loadedLevels = 0;
  varOffset = 0;
  bushu = strokes = grade = classical = 0;
  nelson = haig = halpern = 0;
  skip_type = skip_1 = skip_2 = 0;
  on_yomi.clear();
  kun_yomi.clear();
  meanings.clear();
  nanori.clear();
  pinyin.clear();
  korean.clear();
  hasExtend = false;
  md_long = md_short_vol = md_short_kanji = 0;
  md_p = md_x = false;
  sh_rstroke = sh_radical = sh_ostroke = sh_index = 0;
  fc_main = -1;
  fc_index = 0;
  fc_main2 = -1;
  fc_index2 = 0;
  freq = sh_kana = henshall = gakken = heisig = 0;
  oneill = oneill_ek = halpern_kld = deroo = 0;
  readwrite = tuttlecard = kanjiway = kanjicontext = 0;
  kanjiguide = busypeople = 0;
  xrefs.clear();
  jis = sjis = unicode = 0;
}

QString KanjiInfoRecord::skipString() const {
  if (!skip_type) return QString();
  return QString("%1-%2-%3").arg(skip_type).arg(skip_1).arg(skip_2);
}

QString KanjiInfoRecord::morohashiString() const {
  if (!md_long) return QString();
  QString s = QString::number(md_long);
  if (md_x) s += 'X';
  else if (md_p) s += 'P';

  if (md_short_vol) {
    s += QString("  %1.%2")
             .arg(md_short_vol)
             .arg(md_short_kanji, 4, 10, QChar('0'));
  }
  return s;
}

QString KanjiInfoRecord::spahnString() const {
  if (!sh_rstroke && !sh_ostroke) return QString();
  return QString("%1%2%3.%4")
      .arg(sh_rstroke)
      .arg(QChar('a' + sh_radical))
      .arg(sh_ostroke)
      .arg(sh_index);
}

QString KanjiInfoRecord::fourCornersString() const {
  QString s;
  if (fc_main >= 0)
    s = QString("%1.%2").arg(fc_main, 4, 10, QChar('0')).arg(fc_index);
  if (fc_main2 >= 0) {
    if (!s.isEmpty()) s += "  ";
    s += QString("%1.%2").arg(fc_main2, 4, 10, QChar('0')).arg(fc_index2);
  }
  return s;
}

QString KanjiInfoRecord::busyPeopleString() const {
  if (!busypeople) return QString();
  return QString("%1.%2").arg(busypeople >> 8).arg(busypeople & 0xFF);
}

//===================================================================
//  KanjiInfoData
//===================================================================

KanjiInfoData::KanjiInfoData()
    : m_loaded(false), m_flags(0), m_count(0), m_lastJis(0) {}

KanjiInfoData::~KanjiInfoData() {}

//-------------------------------------------------------------------
//  Load the kanjinfo.dat file
//-------------------------------------------------------------------
bool KanjiInfoData::loadFile(const QString &path) {
  QFile file(path);
  if (!file.open(QIODevice::ReadOnly)) {
    qWarning() << "KanjiInfoData: Cannot open" << path;
    return false;
  }

  m_fileData = file.readAll();
  file.close();

  if (m_fileData.size() < HEADER_SIZE) {
    qWarning() << "KanjiInfoData: File too small:" << path;
    return false;
  }

  const quint8 *data = reinterpret_cast<const quint8 *>(m_fileData.constData());

  // Read header (little-endian)
  quint32 magic = data[0] | (data[1] << 8) | (data[2] << 16) | (data[3] << 24);
  if (magic != KINFO_MAGIC) {
    qWarning() << "KanjiInfoData: Bad magic number:"
               << QString::number(magic, 16)
               << "expected" << QString::number(KINFO_MAGIC, 16);
    return false;
  }

  m_flags   = data[4] | (data[5] << 8) | (data[6] << 16) | (data[7] << 24);
  m_count   = data[8] | (data[9] << 8);
  m_lastJis = data[10] | (data[11] << 8);

  qDebug() << "KanjiInfoData: Loaded" << path
           << "flags=" << QString::number(m_flags, 16)
           << "count=" << m_count
           << "lastJis=" << QString::number(m_lastJis, 16);

  // Build Unicode↔JIS mapping
  buildUnicodeToJisMap();

  m_loaded = true;
  return true;
}

//-------------------------------------------------------------------
//  Build the Unicode to JIS mapping table
//
//  We use Qt's text codec to map each possible JIS code point to
//  its Unicode equivalent, then build a reverse map.
//-------------------------------------------------------------------
void KanjiInfoData::buildUnicodeToJisMap() {
  m_unicodeToJis.clear();

  // We use QStringDecoder for ISO-2022-JP to map JIS to Unicode.
  // JIS X 0208 covers rows 0x21-0x74, cells 0x21-0x7E.
  // Each row+cell maps to a unique character.
  //
  // We'll build the mapping by encoding each JIS point as a
  // 2-byte EUC-JP sequence (JIS + 0x8080) and decoding it.

  auto decoder = QStringDecoder("EUC-JP");
  if (!decoder.isValid()) {
    qWarning() << "KanjiInfoData: EUC-JP decoder not available (ICU not linked?)";
    // Without ICU the string-name codec won't resolve; the panel will
    // still work but cannot map Unicode characters to kanjinfo.dat indices.
    return;
  }

  for (int row = 0x21; row <= 0x74; row++) {
    for (int cell = 0x21; cell <= 0x7E; cell++) {
      // EUC-JP encoding: row|0x80, cell|0x80
      char eucBytes[2];
      eucBytes[0] = static_cast<char>(row | 0x80);
      eucBytes[1] = static_cast<char>(cell | 0x80);

      QByteArrayView eucBa(eucBytes, 2);

      auto freshDecoder = QStringDecoder("EUC-JP");
      QString result = freshDecoder(eucBa);

      if (!result.isEmpty() && result[0].unicode() != 0xFFFD) {
        quint16 jisCode = (row << 8) | cell;
        ushort  uniCode = result[0].unicode();
        m_unicodeToJis[uniCode] = jisCode;
      }
    }
  }

  qDebug() << "KanjiInfoData: Built Unicode→JIS map with"
           << m_unicodeToJis.size() << "entries";
}

//-------------------------------------------------------------------
//  Convert Unicode code point to JIS
//-------------------------------------------------------------------
int KanjiInfoData::unicodeToJis(ushort unicode) const {
  auto it = m_unicodeToJis.find(unicode);
  if (it != m_unicodeToJis.end())
    return it.value();
  return 0;
}

//-------------------------------------------------------------------
//  Convert JIS code to database index
//  Formula from original: ch = (ch & 0x7f7f) - 0x3021;
//                         index = HIBYTE(ch)*94 + LOBYTE(ch);
//-------------------------------------------------------------------
int KanjiInfoData::jisToIndex(int jis) const {
  int masked = (jis & 0x7F7F) - 0x3021;
  int row  = (masked >> 8) & 0xFF;
  int cell = masked & 0xFF;
  if (row < 0 || cell < 0 || cell >= 94) return -1;
  return row * 94 + cell;
}

//-------------------------------------------------------------------
//  JIS to Shift-JIS conversion
//-------------------------------------------------------------------
int KanjiInfoData::jisToSjis(int jis) {
  int j1 = (jis >> 8) & 0x7F;
  int j2 = jis & 0x7F;

  int s1, s2;
  if (j1 <= 0x5E) {
    s1 = ((j1 + 1) >> 1) + 0x70;
  } else {
    s1 = ((j1 + 1) >> 1) + 0xB0;
  }
  if (j1 & 1) {
    s2 = j2 + 0x1F;
    if (s2 >= 0x7F) s2++;
  } else {
    s2 = j2 + 0x7E;
  }
  return (s1 << 8) | s2;
}

//-------------------------------------------------------------------
//  Get full kanji information for a Unicode character
//-------------------------------------------------------------------
//-------------------------------------------------------------------
//  Get kanji information for a Unicode character up to specified levels
//-------------------------------------------------------------------
KanjiInfoRecord KanjiInfoData::getInfo(QChar ch, int levels) const {
  KanjiInfoRecord rec;
  if (!m_loaded) return rec;

  ushort ucode = ch.unicode();
  rec.unicode = ucode;

  // Convert Unicode to JIS
  int jis = unicodeToJis(ucode);
  if (jis == 0) {
    // Not a JIS character — still set basic info
    return rec;
  }

  rec.jis  = jis;
  rec.sjis = jisToSjis(jis);

  // Check if it's in the kanji range (row >= 0x30)
  int hiRow = (jis >> 8) & 0x7F;
  if (hiRow < 0x30) {
    // Kana or symbol — no kanjinfo.dat entry, but JIS code is set
    return rec;
  }

  // Check against last_jis
  if (jis > m_lastJis) return rec;

  // Get database index
  int index = jisToIndex(jis);
  if (index < 0) return rec;

  // Read fixed kinfo structure
  readFixedInfo(index, rec);
  rec.valid = true;
  rec.loadedLevels = INFO_FIXED;

  // Read variable data if requested (INFO_STRINGS or INFO_EXTEND)
  int neededVariable = levels & (INFO_STRINGS | INFO_EXTEND);
  if (neededVariable != 0 && rec.varOffset > 0 && rec.varOffset < m_fileData.size()) {
    readVariableInfo(index, rec.varOffset, rec, neededVariable);
  }

  return rec;
}

//-------------------------------------------------------------------
//  Ensure specific info levels are loaded into an existing record
//-------------------------------------------------------------------
bool KanjiInfoData::ensureLoaded(KanjiInfoRecord &rec, int levels) const {
  if (!rec.valid || !m_loaded) return false;

  int missingLevels = levels & ~rec.loadedLevels;
  if (missingLevels == 0) {
    return true; // Already loaded requested levels
  }

  int index = jisToIndex(rec.jis);
  if (index < 0) return false;

  if (missingLevels & INFO_FIXED) {
    readFixedInfo(index, rec);
    rec.loadedLevels |= INFO_FIXED;
  }

  int neededVariable = missingLevels & (INFO_STRINGS | INFO_EXTEND);
  if (neededVariable != 0 && rec.varOffset > 0 && rec.varOffset < m_fileData.size()) {
    readVariableInfo(index, rec.varOffset, rec, neededVariable);
  }

  return true;
}

//-------------------------------------------------------------------
//  Get just the stroke count
//-------------------------------------------------------------------
int KanjiInfoData::getStrokeCount(QChar ch) const {
  if (!m_loaded) return 0;

  int jis = unicodeToJis(ch.unicode());
  if (jis == 0 || jis > m_lastJis) return 0;

  int index = jisToIndex(jis);
  if (index < 0) return 0;

  int bytePos = HEADER_SIZE + index * KINFO_SIZE;
  if (bytePos + 2 > m_fileData.size()) return 0;

  const quint8 *p = reinterpret_cast<const quint8 *>(m_fileData.constData()) + bytePos;

  // Bytes 0-1: bushu(8) | strokes(5) | on(3)
  // As little-endian uint16: bits[7:0]=bushu, bits[12:8]=strokes, bits[15:13]=on
  quint16 w0 = p[0] | (p[1] << 8);
  return (w0 >> 8) & 0x1F;  // strokes
}

//-------------------------------------------------------------------
//  Read the 14-byte packed kinfo structure
//
//  Layout (little-endian, packed at 2-byte boundaries):
//    Bytes 0-1:   bushu(8) | strokes(5) | on(3)
//    Bytes 2-3:   grade(4) | imi(4) | skip_t(3) | skip_1(5)
//    Bytes 4-5:   skip_2(5) | pinyin(1) | kun(5) | nan(5)
//    Bytes 6-7:   extra(1) | halpern(15)
//    Bytes 8-9:   korean(1) | nelson(15)
//    Bytes 10-11: haig(16)
//    Bytes 12-15: classical(8) | offset(24)
//-------------------------------------------------------------------
void KanjiInfoData::readFixedInfo(int index, KanjiInfoRecord &rec) const {
  int bytePos = HEADER_SIZE + index * KINFO_SIZE;
  if (bytePos + KINFO_SIZE > m_fileData.size()) return;

  const quint8 *p = reinterpret_cast<const quint8 *>(m_fileData.constData()) + bytePos;

  // Word 0: bushu(8) | strokes(5) | on(3)
  quint16 w0 = p[0] | (p[1] << 8);
  rec.bushu   = w0 & 0xFF;
  rec.strokes = (w0 >> 8) & 0x1F;

  // Word 1: grade(4) | imi(4) | skip_t(3) | skip_1(5)
  quint16 w1 = p[2] | (p[3] << 8);
  rec.grade     = w1 & 0x0F;
  rec.skip_type = (w1 >> 8) & 0x07;
  rec.skip_1    = (w1 >> 11) & 0x1F;

  // Word 2: skip_2(5) | pinyin(1) | kun(5) | nan(5)
  quint16 w2 = p[4] | (p[5] << 8);
  rec.skip_2    = w2 & 0x1F;

  // Word 3: extra(1) | halpern(15)
  quint16 w3 = p[6] | (p[7] << 8);
  int hasExtra  = w3 & 0x01;
  rec.halpern   = (w3 >> 1) & 0x7FFF;

  // Word 4: korean(1) | nelson(15)
  quint16 w4 = p[8] | (p[9] << 8);
  rec.nelson    = (w4 >> 1) & 0x7FFF;

  // Word 5: haig(16)
  rec.haig = p[10] | (p[11] << 8);

  // DWord 3: classical(8) | offset(24)
  quint32 dw = p[12] | (p[13] << 8) | (p[14] << 16) | (p[15] << 24);
  rec.classical = dw & 0xFF;
  rec.varOffset = (dw >> 8) & 0xFFFFFF;

  rec.hasExtend = (hasExtra != 0);
}

//-------------------------------------------------------------------
//  Read the variable part (readings, meanings, extended data)
//-------------------------------------------------------------------
void KanjiInfoData::readVariableInfo(int index,
                                     int offset,
                                     KanjiInfoRecord &rec,
                                     int levels) const {
  if (index < 0 || offset <= 0 || offset >= m_fileData.size()) return;

  int bytePos = HEADER_SIZE + index * KINFO_SIZE;
  if (bytePos + KINFO_SIZE > m_fileData.size()) return;

  const quint8 *kp = reinterpret_cast<const quint8 *>(m_fileData.constData()) + bytePos;

  quint16 w0 = kp[0] | (kp[1] << 8);
  int numOn  = (w0 >> 13) & 0x07;

  quint16 w1 = kp[2] | (kp[3] << 8);
  int numImi = (w1 >> 4) & 0x0F;

  quint16 w2 = kp[4] | (kp[5] << 8);
  int numPinyin = (w2 >> 5) & 0x01;
  int numKun    = (w2 >> 6) & 0x1F;
  int numNan    = (w2 >> 11) & 0x1F;

  quint16 w3 = kp[6] | (kp[7] << 8);
  int hasExtra = w3 & 0x01;

  quint16 w4 = kp[8] | (kp[9] << 8);
  int numKorean = w4 & 0x01;

  // Now read the variable data starting at 'offset'
  const quint8 *ptr = reinterpret_cast<const quint8 *>(m_fileData.constData()) + offset;
  const quint8 *end = reinterpret_cast<const quint8 *>(m_fileData.constData()) + m_fileData.size();

  bool loadStrings = (levels & INFO_STRINGS) != 0;
  bool loadExtend  = (levels & INFO_EXTEND) != 0;

  // --- Strings section ---
  if (loadStrings) {
    if (numKorean && ptr < end) rec.korean = decodeMeaning(ptr);
    if (numPinyin && ptr < end) rec.pinyin = decodeMeaning(ptr);

    for (int i = 0; i < numImi && ptr < end; i++) rec.meanings.append(decodeMeaning(ptr));
    for (int i = 0; i < numOn && ptr < end; i++)  rec.on_yomi.append(decodeReading(ptr, 0x3080));  // Katakana: JIS cell + 0x3080 = Unicode
    for (int i = 0; i < numKun && ptr < end; i++) rec.kun_yomi.append(decodeReading(ptr, 0x3020));  // Hiragana: JIS cell + 0x3020 = Unicode
    for (int i = 0; i < numNan && ptr < end; i++) rec.nanori.append(decodeReading(ptr, 0x3020));   // Nanori: hiragana

    rec.loadedLevels |= INFO_STRINGS;
  } else if (loadExtend) {
    // Skip string section to reach extended data
    if (numKorean && ptr < end) skipString(ptr);
    if (numPinyin && ptr < end) skipString(ptr);

    for (int i = 0; i < numImi && ptr < end; i++) skipString(ptr);
    for (int i = 0; i < numOn && ptr < end; i++)  skipString(ptr);
    for (int i = 0; i < numKun && ptr < end; i++) skipString(ptr);
    for (int i = 0; i < numNan && ptr < end; i++) skipString(ptr);
  }

  // --- Extended section ---
  if (loadExtend && hasExtra && ptr < end) {
    rec.hasExtend = true;

    // Read fixed extend structure (10 bytes)
    if (ptr + EXTEND_SIZE <= end) {
      const quint8 *ep = ptr;

      // Bytes 0-1: md_long (16-bit LE)
      rec.md_long = ep[0] | (ep[1] << 8);

      // Bytes 2-5: md_short1(4) | md_short2(13) | sh_rstroke(5) | sh_radical(5) | sh_ostroke(5)
      quint32 ed0 = ep[2] | (ep[3] << 8) | (ep[4] << 16) | (ep[5] << 24);
      rec.md_short_vol   = ed0 & 0x0F;
      rec.md_short_kanji = (ed0 >> 4) & 0x1FFF;
      rec.sh_rstroke     = (ed0 >> 17) & 0x1F;
      rec.sh_radical     = (ed0 >> 22) & 0x1F;
      rec.sh_ostroke     = (ed0 >> 27) & 0x1F;

      // Bytes 6-9: sh_index(6) | fc_main(14) | fc_index(4) | fc_index2(4) | md_p(1) | md_x(1)
      quint32 ed1 = ep[6] | (ep[7] << 8) | (ep[8] << 16) | (ep[9] << 24);
      rec.sh_index  = ed1 & 0x3F;
      rec.fc_main   = (ed1 >> 6) & 0x3FFF;
      if (rec.fc_main == 0x3FFF) rec.fc_main = -1;  // Sentinel for "no data"
      rec.fc_index  = (ed1 >> 20) & 0x0F;
      rec.fc_index2 = (ed1 >> 24) & 0x0F;
      rec.md_p      = ((ed1 >> 28) & 0x01) != 0;
      rec.md_x      = ((ed1 >> 29) & 0x01) != 0;

      ptr += EXTEND_SIZE;
    }

    // Read variable extended fields (tag + 2-byte value)
    rec.fc_main2 = -1;
    while (ptr + 2 < end && *ptr != 0) {
      char tag = static_cast<char>(*ptr);
      ptr++;
      quint16 val = ptr[0] | (ptr[1] << 8);
      ptr += 2;

      // Lowercase tags are cross-references
      if (tag >= 'a' && tag <= 'z') {
        KanjiXRef xref;
        xref.type = tag;
        xref.value = val;
        rec.xrefs.append(xref);
        continue;
      }

      switch (tag) {
        case 'B': rec.busypeople   = val; break;
        case 'C': rec.kanjiway     = val; break;
        case 'D': rec.deroo        = val; break;
        case 'E': rec.henshall     = val; break;
        case 'F': rec.freq         = val; break;
        case 'G': rec.kanjiguide   = val; break;
        case 'H': rec.halpern_kld  = val; break;
        case 'I': rec.sh_kana      = val; break;
        case 'J': rec.kanjicontext = val; break;
        case 'K': rec.gakken       = val; break;
        case 'L': rec.heisig       = val; break;
        case 'N': rec.oneill_ek    = val; break;
        case 'O': rec.oneill       = val; break;
        case 'Q': rec.fc_main2     = val; break;
        case 'S': rec.readwrite    = val; break;
        case 'T': rec.tuttlecard   = val; break;
        default: break;
      }
    }

    rec.loadedLevels |= INFO_EXTEND;
  }
}

//-------------------------------------------------------------------
//  Decode a compressed kana reading to Unicode string
//
//  The readings are stored as single-byte compressed characters
//  using JIS X 0208 cell values (the high byte 0x24/0x25 is stripped).
//  To convert to Unicode: base + JIS_cell_value.
//  Bases: 0x3080 for katakana, 0x3020 for hiragana.
//  Special codes:
//  - 0x1F = katakana dash (ー, U+30FC)
//  - High bit set (0x80) = start of okurigana, shown as '('
//  - The string is null-terminated
//-------------------------------------------------------------------
QString KanjiInfoData::decodeReading(const quint8 *&ptr, ushort base) {
  QString result;
  bool okurigana = false;

  while (*ptr) {
    quint8 b = *ptr;
    if (b == 0x1F) {
      result += QChar(0x30FC);  // Katakana dash ー
    } else {
      if (b & 0x80) {
        result += '(';
        okurigana = true;
      }
      result += QChar(base + (b & 0x7F));
    }
    ptr++;
  }
  if (okurigana) {
    result += ')';
  }
  ptr++;  // skip null terminator
  return result;
}

//-------------------------------------------------------------------
//  Decode a meaning string (null-terminated ASCII/UTF-8)
//-------------------------------------------------------------------
QString KanjiInfoData::decodeMeaning(const quint8 *&ptr) {
  QByteArray ba;
  while (*ptr) {
    ba.append(static_cast<char>(*ptr));
    ptr++;
  }
  ptr++;  // skip null terminator
  return QString::fromUtf8(ba);
}

//-------------------------------------------------------------------
//  Skip a null-terminated string
//-------------------------------------------------------------------
void KanjiInfoData::skipString(const quint8 *&ptr) {
  while (*ptr) ptr++;
  ptr++;  // skip null terminator
}

//-------------------------------------------------------------------
//  Get the Unicode radical character for a bushu number (1–214)
//
//  Uses the Kangxi Radicals Unicode block U+2F00–U+2FD5, which
//  provides exactly 214 characters, one per radical.
//-------------------------------------------------------------------
QChar KanjiInfoData::bushuSymbol(int bushu) {
  if (bushu >= 1 && bushu <= 214)
    return QChar(0x2EFF + bushu);  // U+2F00 = radical #1
  return QChar();
}

//-------------------------------------------------------------------
//  Get a human-readable character type name
//
//  Determines the type from the JIS code's row byte, matching the
//  original JWPce CHARTYPE_* classification:
//    Row 0x21–0x22: Symbol       Row 0x23: JASCII (full-width ASCII)
//    Row 0x24: Hiragana          Row 0x25: Katakana
//    Row 0x26: Greek             Row 0x27: Cyrillic
//    Row 0x28–0x2F: Reserved
//    Row 0x30–0x4F: Kanji Level 1 (JIS first level)
//    Row 0x50–0x74: Kanji Level 2 (JIS second level)
//
//  Falls back to Unicode range detection when JIS code is 0.
//-------------------------------------------------------------------
QString KanjiInfoData::charTypeName(QChar ch, int jisCode) {
  // When we have a JIS code, classify by row (matches original logic)
  if (jisCode) {
    int row = (jisCode >> 8) & 0x7F;
    if (row == 0x21 || row == 0x22) return QObject::tr("Symbol");
    if (row == 0x23)                return QObject::tr("Full-width ASCII");
    if (row == 0x24)                return QObject::tr("Hiragana");
    if (row == 0x25)                return QObject::tr("Katakana");
    if (row == 0x26)                return QObject::tr("Greek");
    if (row == 0x27)                return QObject::tr("Cyrillic");
    if (row >= 0x28 && row <= 0x2F) return QObject::tr("Reserved");
    if (row >= 0x30 && row <= 0x4F) return QObject::tr("Kanji Level 1");
    if (row >= 0x50 && row <= 0x74) return QObject::tr("Kanji Level 2");
    return QObject::tr("Unknown");
  }

  // Fallback: classify by Unicode range
  ushort u = ch.unicode();
  if (u <= 0x007F)                    return QObject::tr("ASCII");
  if (u <= 0x00FF)                    return QObject::tr("Extended ASCII");
  if (u >= 0x3041 && u <= 0x3096)     return QObject::tr("Hiragana");
  if (u >= 0x30A1 && u <= 0x30F6)     return QObject::tr("Katakana");
  if (u >= 0x4E00 && u <= 0x9FFF)     return QObject::tr("CJK Kanji");
  if (u >= 0x3400 && u <= 0x4DBF)     return QObject::tr("CJK Extension A");
  if (u >= 0xFF01 && u <= 0xFF5E)     return QObject::tr("Full-width ASCII");
  if (u >= 0x0391 && u <= 0x03C9)     return QObject::tr("Greek");
  if (u >= 0x0410 && u <= 0x044F)     return QObject::tr("Cyrillic");
  if (u >= 0x3000 && u <= 0x303F)     return QObject::tr("CJK Symbol");
  return QObject::tr("Character");
}

//-------------------------------------------------------------------
//  Get a human-readable label for a cross-reference type code
//
//  Matches the original format_xref() switch:
//    'h' = Halpern       'n' = Nelson        'o' = O'Neill
//    'k' = JIS 0208      'j' = JIS 0212      'z' = SKIP
//    'd' = De Roo
//-------------------------------------------------------------------
QString KanjiInfoData::xrefTypeName(char type) {
  switch (type) {
    case 'h': return QObject::tr("Halpern");
    case 'n': return QObject::tr("Nelson");
    case 'o': return QObject::tr("O'Neill");
    case 'k': return QObject::tr("JIS 0208");
    case 'j': return QObject::tr("JIS 0212");
    case 'z': return QObject::tr("SKIP");
    case 'd': return QObject::tr("De Roo");
    default:  return QObject::tr("Ref(%1)").arg(QChar(type));
  }
}

//-------------------------------------------------------------------
//  Format a cross-reference entry as a display string
//
//  Most types are simply "Label: value".
//  The 'z' (SKIP) type encodes a SKIP code plus a miss-classification
//  reason in the 16-bit value:
//    bits [15:13] = reason (1=position, 2=stroke, 3=both, 4=Breen)
//    bits [12:10] = type
//    bits  [9:5]  = first number
//    bits  [4:0]  = second number
//-------------------------------------------------------------------
QString KanjiInfoData::formatXref(const KanjiXRef &xref) {
  QString label = xrefTypeName(xref.type);

  if (xref.type == 'z') {
    // Decode SKIP cross-reference with miss-classification
    int reason = (xref.value >> 13) & 0x07;
    int stype  = (xref.value >> 10) & 0x07;
    int s1     = (xref.value >>  5) & 0x1F;
    int s2     = xref.value & 0x1F;

    static const char *reasons[] = {
      "", "position", "stroke", "position+stroke", "Breen"
    };
    const char *r = (reason >= 1 && reason <= 4) ? reasons[reason] : "?";

    return QString("%1: %2-%3-%4 (%5)")
        .arg(label).arg(stype).arg(s1).arg(s2).arg(r);
  }

  if (xref.type == 'k' || xref.type == 'j') {
    // JIS codes displayed in hex
    return QString("%1: %2")
        .arg(label)
        .arg(xref.value, 4, 16, QChar('0')).toUpper();
  }

  return QString("%1: %2").arg(label).arg(xref.value);
}

//-------------------------------------------------------------------
//  Get romaji equivalent for a kana character
//
//  Uses a static reverse-lookup table mapping each hiragana and
//  katakana code point to its standard romaji representation.
//  Small kana (ぁ, ァ, etc.) are mapped to their lowercase forms.
//-------------------------------------------------------------------
QString KanjiInfoData::kanaToRomaji(QChar ch) {
  // Build the reverse table once (hiragana Unicode → romaji)
  static QHash<ushort, QString> table = {
    // Hiragana
    {0x3041, "a"},  {0x3042, "a"},  {0x3043, "i"},  {0x3044, "i"},
    {0x3045, "u"},  {0x3046, "u"},  {0x3047, "e"},  {0x3048, "e"},
    {0x3049, "o"},  {0x304A, "o"},
    {0x304B, "ka"}, {0x304C, "ga"}, {0x304D, "ki"}, {0x304E, "gi"},
    {0x304F, "ku"}, {0x3050, "gu"}, {0x3051, "ke"}, {0x3052, "ge"},
    {0x3053, "ko"}, {0x3054, "go"},
    {0x3055, "sa"}, {0x3056, "za"}, {0x3057, "shi"},{0x3058, "ji"},
    {0x3059, "su"}, {0x305A, "zu"}, {0x305B, "se"}, {0x305C, "ze"},
    {0x305D, "so"}, {0x305E, "zo"},
    {0x305F, "ta"}, {0x3060, "da"}, {0x3061, "chi"},{0x3062, "di"},
    {0x3063, "tsu"},{0x3064, "tsu"},{0x3065, "du"}, {0x3066, "te"},
    {0x3067, "de"}, {0x3068, "to"}, {0x3069, "do"},
    {0x306A, "na"}, {0x306B, "ni"}, {0x306C, "nu"}, {0x306D, "ne"},
    {0x306E, "no"},
    {0x306F, "ha"}, {0x3070, "ba"}, {0x3071, "pa"}, {0x3072, "hi"},
    {0x3073, "bi"}, {0x3074, "pi"}, {0x3075, "fu"}, {0x3076, "bu"},
    {0x3077, "pu"}, {0x3078, "he"}, {0x3079, "be"}, {0x307A, "pe"},
    {0x307B, "ho"}, {0x307C, "bo"}, {0x307D, "po"},
    {0x307E, "ma"}, {0x307F, "mi"}, {0x3080, "mu"}, {0x3081, "me"},
    {0x3082, "mo"},
    {0x3083, "ya"}, {0x3084, "ya"}, {0x3085, "yu"}, {0x3086, "yu"},
    {0x3087, "yo"}, {0x3088, "yo"},
    {0x3089, "ra"}, {0x308A, "ri"}, {0x308B, "ru"}, {0x308C, "re"},
    {0x308D, "ro"},
    {0x308E, "wa"}, {0x308F, "wa"}, {0x3090, "wi"}, {0x3091, "we"},
    {0x3092, "wo"}, {0x3093, "n"},
    {0x3094, "vu"},
    // Katakana — same offset: katakana = hiragana + 0x60
    {0x30A1, "a"},  {0x30A2, "a"},  {0x30A3, "i"},  {0x30A4, "i"},
    {0x30A5, "u"},  {0x30A6, "u"},  {0x30A7, "e"},  {0x30A8, "e"},
    {0x30A9, "o"},  {0x30AA, "o"},
    {0x30AB, "ka"}, {0x30AC, "ga"}, {0x30AD, "ki"}, {0x30AE, "gi"},
    {0x30AF, "ku"}, {0x30B0, "gu"}, {0x30B1, "ke"}, {0x30B2, "ge"},
    {0x30B3, "ko"}, {0x30B4, "go"},
    {0x30B5, "sa"}, {0x30B6, "za"}, {0x30B7, "shi"},{0x30B8, "ji"},
    {0x30B9, "su"}, {0x30BA, "zu"}, {0x30BB, "se"}, {0x30BC, "ze"},
    {0x30BD, "so"}, {0x30BE, "zo"},
    {0x30BF, "ta"}, {0x30C0, "da"}, {0x30C1, "chi"},{0x30C2, "di"},
    {0x30C3, "tsu"},{0x30C4, "tsu"},{0x30C5, "du"}, {0x30C6, "te"},
    {0x30C7, "de"}, {0x30C8, "to"}, {0x30C9, "do"},
    {0x30CA, "na"}, {0x30CB, "ni"}, {0x30CC, "nu"}, {0x30CD, "ne"},
    {0x30CE, "no"},
    {0x30CF, "ha"}, {0x30D0, "ba"}, {0x30D1, "pa"}, {0x30D2, "hi"},
    {0x30D3, "bi"}, {0x30D4, "pi"}, {0x30D5, "fu"}, {0x30D6, "bu"},
    {0x30D7, "pu"}, {0x30D8, "he"}, {0x30D9, "be"}, {0x30DA, "pe"},
    {0x30DB, "ho"}, {0x30DC, "bo"}, {0x30DD, "po"},
    {0x30DE, "ma"}, {0x30DF, "mi"}, {0x30E0, "mu"}, {0x30E1, "me"},
    {0x30E2, "mo"},
    {0x30E3, "ya"}, {0x30E4, "ya"}, {0x30E5, "yu"}, {0x30E6, "yu"},
    {0x30E7, "yo"}, {0x30E8, "yo"},
    {0x30E9, "ra"}, {0x30EA, "ri"}, {0x30EB, "ru"}, {0x30EC, "re"},
    {0x30ED, "ro"},
    {0x30EE, "wa"}, {0x30EF, "wa"}, {0x30F0, "wi"}, {0x30F1, "we"},
    {0x30F2, "wo"}, {0x30F3, "n"},
    {0x30F4, "vu"}, {0x30F5, "ka"}, {0x30F6, "ke"},
    // Long vowel mark
    {0x30FC, "-"},
  };

  auto it = table.constFind(ch.unicode());
  if (it != table.constEnd())
    return it.value();
  return QString();
}

//-------------------------------------------------------------------
//  Get the name of a fullwidth Greek letter
//
//  Matches the original JWPce greek[] table for JIS row 0x26.
//  Unicode fullwidth Greek: uppercase Α–Ω = U+0391–U+03A9,
//  lowercase α–ω = U+03B1–U+03C9 (standard Greek block used by
//  JIS X 0208 row 0x26 after Unicode mapping).
//-------------------------------------------------------------------
QString KanjiInfoData::greekName(QChar ch) {
  static const char *names[] = {
    "alpha", "beta", "gamma", "delta", "epsilon", "zeta",
    "eta", "theta", "iota", "kappa", "lambda", "mu",
    "nu", "xi", "omicron", "pi", "rho", "sigma",
    "tau", "upsilon", "phi", "chi", "psi", "omega"
  };

  ushort u = ch.unicode();

  // Uppercase Greek: Α(U+0391) through Ω(U+03A9), skip Σ(U+03A2)
  if (u >= 0x0391 && u <= 0x03A9 && u != 0x03A2) {
    int idx = u - 0x0391;
    if (u > 0x03A2) idx--;  // Skip the gap at 0x03A2
    if (idx >= 0 && idx < 24)
      return QString::fromLatin1(names[idx]);
  }

  // Lowercase Greek: α(U+03B1) through ω(U+03C9), skip ς(U+03C2 final sigma)
  if (u >= 0x03B1 && u <= 0x03C9 && u != 0x03C2) {
    int idx = u - 0x03B1;
    if (u > 0x03C2) idx--;  // Skip final sigma
    if (idx >= 0 && idx < 24)
      return QString::fromLatin1(names[idx]);
  }

  return QString();
}

//-------------------------------------------------------------------
//  Get the name of a fullwidth Cyrillic letter
//
//  Matches the original JWPce cyr1[]/cyr2[] tables for JIS row 0x27.
//  Unicode Cyrillic: uppercase А–Я = U+0410–U+042F,
//  lowercase а–я = U+0430–U+044F.
//  Returns the primary transliteration name.
//-------------------------------------------------------------------
QString KanjiInfoData::cyrillicName(QChar ch) {
  static const char *names[] = {
    "a", "be", "ve", "ge", "de", "ye", "yo", "zhe",
    "ze", "i", "short i", "ka", "el", "em", "en", "o",
    "pe", "er", "es", "te", "u", "ef", "kha", "tse",
    "che", "sha", "shcha", "hard sign", "yery", "soft sign",
    "e", "yu", "ya"
  };

  ushort u = ch.unicode();

  // Uppercase: А(U+0410) through Я(U+042F)
  if (u >= 0x0410 && u <= 0x042F) {
    int idx = u - 0x0410;
    if (idx < 33)
      return QString::fromLatin1(names[idx]);
  }

  // Lowercase: а(U+0430) through я(U+044F)
  if (u >= 0x0430 && u <= 0x044F) {
    int idx = u - 0x0430;
    if (idx < 33)
      return QString::fromLatin1(names[idx]);
  }

  return QString();
}
