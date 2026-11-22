//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Information Data Parser                  //
//                                                                   //
//  Reads the kanjinfo.dat binary database originally created for   //
//  JWPce/JWPxp.  Ported from jwp_info.h/.cpp by Glenn Rosenthal.  //
//                                                                   //
//  The binary format uses packed bitfield structures at 2-byte     //
//  alignment.  This port extracts fields manually from raw bytes   //
//  for full portability across compilers and platforms.             //
//                                                                   //
//===================================================================//

#ifndef KANJINFODATA_H
#define KANJINFODATA_H

#include <QByteArray>
#include <QChar>
#include <QHash>
#include <QString>
#include <QStringList>
#include <QVector>

//-------------------------------------------------------------------
//  Flags indicating what fields are present in the kanjinfo.dat file
//-------------------------------------------------------------------
#define KIFLAG_PINYIN  0x0001
#define KIFLAG_KOREAN  0x0002
#define KIFLAG_NANORI  0x0004
#define KIFLAG_EXTRA   0x0008
#define KIFLAG_EVAR    0x0010
#define KIFLAG_XREF    0x0020

//-------------------------------------------------------------------
//  Info levels for selective / lazy decoding of kanji information
//-------------------------------------------------------------------
enum InfoLevel {
  INFO_FIXED   = 0x01,  // Fixed structure (bushu, strokes, grade, skip, nelson, halpern, haig, classical, JIS/SJI/Unicode)
  INFO_STRINGS = 0x02,  // String readings (on-yomi, kun-yomi, nanori) and meanings (English, Pinyin, Korean)
  INFO_EXTEND  = 0x04,  // Extended data (Morohashi, Spahn, 4 Corners, frequency, extra dict refs, xrefs)
  INFO_ALL     = INFO_FIXED | INFO_STRINGS | INFO_EXTEND
};
Q_DECLARE_FLAGS(InfoLevels, InfoLevel)
Q_DECLARE_OPERATORS_FOR_FLAGS(InfoLevels)

//-------------------------------------------------------------------
//  Cross-reference entry from extended data
//-------------------------------------------------------------------
struct KanjiXRef {
  char   type;     // 'h','n','o','k','j','z','d'
  quint16 value;
};

//-------------------------------------------------------------------
//  All decoded information for a single kanji character
//-------------------------------------------------------------------
struct KanjiInfoRecord {
  bool   valid;         // true if this record contains actual data
  int    loadedLevels;  // Bitmask of InfoLevel flags currently loaded
  int    varOffset;     // Offset of variable data in kanjinfo.dat

  // --- Fixed kinfo fields ---
  int    bushu;         // Radical number (Nelson)
  int    strokes;       // Stroke count
  int    grade;         // School grade
  int    classical;     // Classical radical (0 = same as bushu)
  int    nelson;        // Nelson dictionary number
  int    haig;          // New Nelson (edited by Haig)
  int    halpern;       // Halpern dictionary number
  int    skip_type;     // SKIP code type
  int    skip_1;        // SKIP first number
  int    skip_2;        // SKIP second number

  // --- Readings (decoded to Unicode) ---
  QStringList on_yomi;     // On readings (katakana)
  QStringList kun_yomi;    // Kun readings (hiragana with okurigana)
  QStringList meanings;    // English meanings
  QStringList nanori;      // Nanori (name readings)
  QString     pinyin;      // Chinese pinyin
  QString     korean;      // Korean reading

  // --- Extended data ---
  bool   hasExtend;

  // Morohashi Daikanwajiten
  int    md_long;
  int    md_short_vol;
  int    md_short_kanji;
  bool   md_p;          // 'P' code
  bool   md_x;          // 'X' code

  // Spahn & Hadamitzky
  int    sh_rstroke;     // Radical stroke count
  int    sh_radical;     // Radical letter (0-25 => 'a'-'z')
  int    sh_ostroke;     // Other stroke count
  int    sh_index;       // Index within radical+stroke

  // Four corners
  int    fc_main;        // Main 4-digit code (-1 = none)
  int    fc_index;       // 5th corner
  int    fc_main2;       // Secondary code (-1 = none)
  int    fc_index2;      // 5th corner of secondary

  // Variable extended fields
  int    freq;           // Frequency
  int    sh_kana;        // S&H Kana & Kanji
  int    henshall;       // Henshall
  int    gakken;         // Gakken
  int    heisig;         // Heisig
  int    oneill;         // O'Neill Japanese Names
  int    oneill_ek;      // O'Neill Essential Kanji
  int    halpern_kld;    // Halpern Kanji Learners Dictionary
  int    deroo;          // De Roo
  int    readwrite;      // Guide to Reading & Writing Japanese
  int    tuttlecard;     // Tuttle Kanji Cards
  int    kanjiway;       // Kanji Way to Japanese
  int    kanjicontext;   // Kanji in Context
  int    kanjiguide;     // Kodansha Compact Guide
  int    busypeople;     // Japanese for Busy People

  // Cross references
  QVector<KanjiXRef> xrefs;

  // --- JIS/Unicode codes ---
  int    jis;            // JIS code (for display)
  int    sjis;           // Shift-JIS code
  int    unicode;        // Unicode code point

  KanjiInfoRecord();
  void clear();

  // Formatted string helpers
  QString skipString() const;
  QString morohashiString() const;
  QString spahnString() const;
  QString fourCornersString() const;
  QString busyPeopleString() const;
};

//-------------------------------------------------------------------
//  Main class for reading the kanjinfo.dat binary database
//-------------------------------------------------------------------
class KanjiInfoData {
public:
  KanjiInfoData();
  ~KanjiInfoData();

  /**
   * @brief Load the kanjinfo.dat file into memory
   * @param path  Absolute path to kanjinfo.dat
   * @return true on success
   */
  bool loadFile(const QString &path);

  /**
   * @brief Check if the database is loaded
   */
  bool isLoaded() const { return m_loaded; }

  /**
   * @brief Get kanji information for a Unicode character up to specified levels
   * @param ch      The character (Unicode)
   * @param levels  Bitwise OR of InfoLevel flags (default INFO_ALL)
   * @return Populated KanjiInfoRecord (valid=false if not found)
   */
  KanjiInfoRecord getInfo(QChar ch, int levels = INFO_ALL) const;

  /**
   * @brief Ensure specific info levels are loaded into an existing record
   * @param rec     The record to update (modified in-place)
   * @param levels  Bitwise OR of InfoLevel flags to guarantee loaded
   * @return true if record is valid and levels were loaded
   */
  bool ensureLoaded(KanjiInfoRecord &rec, int levels = INFO_ALL) const;

  /**
   * @brief Get just the stroke count for a character
   * @param ch  The character (Unicode)
   * @return Stroke count, or 0 if not found
   */
  int getStrokeCount(QChar ch) const;

  /**
   * @brief Get the Unicode radical character for a bushu number
   * @param bushu  Radical number (1–214)
   * @return The radical character, or QChar() if out of range
   */
  static QChar bushuSymbol(int bushu);

  /**
   * @brief Get the full character type name based on JIS row
   * @param ch       The Unicode character
   * @param jisCode  The JIS X 0208 code (0 if unknown)
   * @return Human-readable type name (e.g. "Kanji Level 1", "Hiragana")
   */
  static QString charTypeName(QChar ch, int jisCode);

  /**
   * @brief Get a human-readable name for a cross-reference type code
   * @param type  The xref type character ('h','n','o','k','j','z','d')
   * @return Human-readable label (e.g. "Nelson", "Halpern")
   */
  static QString xrefTypeName(char type);

  /**
   * @brief Format a cross-reference entry as a display string
   * @param xref  The cross-reference entry
   * @return Formatted string (e.g. "Nelson: 1234")
   */
  static QString formatXref(const KanjiXRef &xref);

  /**
   * @brief Get the romaji equivalent for a kana character
   * @param ch  A hiragana or katakana character
   * @return Romaji string (e.g. "ka", "shi"), or empty if not a kana
   */
  static QString kanaToRomaji(QChar ch);

  /**
   * @brief Get the name of a fullwidth Greek letter
   * @param ch  A fullwidth Greek character (JIS row 0x26)
   * @return Greek letter name (e.g. "alpha", "beta"), or empty
   */
  static QString greekName(QChar ch);

  /**
   * @brief Get the name of a fullwidth Cyrillic letter
   * @param ch  A fullwidth Cyrillic character (JIS row 0x27)
   * @return Cyrillic letter name (e.g. "a", "be", "ve"), or empty
   */
  static QString cyrillicName(QChar ch);

private:
  // Build the Unicode-to-JIS lookup table
  void buildUnicodeToJisMap();

  // Convert a Unicode code point to JIS X 0208
  int unicodeToJis(ushort unicode) const;

  // Convert JIS code to database index
  int jisToIndex(int jis) const;

  // JIS to Shift-JIS conversion
  static int jisToSjis(int jis);

  // Read the fixed kinfo structure at a given index
  void readFixedInfo(int index, KanjiInfoRecord &rec) const;

  // Read the variable part (readings, meanings, extended) for specified levels
  void readVariableInfo(int index, int offset, KanjiInfoRecord &rec, int levels) const;

  // Decode compressed kana reading to Unicode string
  static QString decodeReading(const quint8 *&ptr, ushort base);

  // Decode meaning string (ASCII/UTF-8)
  static QString decodeMeaning(const quint8 *&ptr);

  // Skip a null-terminated string
  static void skipString(const quint8 *&ptr);

  bool         m_loaded;
  QByteArray   m_fileData;       // Entire file cached in memory
  quint32      m_flags;          // KIFLAG_* flags
  quint16      m_count;          // Number of entries
  quint16      m_lastJis;        // Highest JIS code

  // Header size: magic(4) + flags(4) + count(2) + lastJis(2) = 12
  static const int HEADER_SIZE = 12;
  // Size of one packed kinfo entry
  static const int KINFO_SIZE = 16;
  // Size of one packed extend entry
  static const int EXTEND_SIZE = 10;

  // Unicode → JIS mapping
  QHash<ushort, quint16> m_unicodeToJis;
};

#endif // KANJINFODATA_H
