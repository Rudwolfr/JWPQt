//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - WNN Kana-Kanji Conversion Dictionary           //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  This module loads the WNN dictionary files (wnn.dat, wnn.dix)   //
//  from the original JWPce/JWPxp distribution and provides fast    //
//  kana-to-kanji conversion with verb conjugation support.         //
//                                                                   //
//===================================================================//

#ifndef WNNDICT_H
#define WNNDICT_H

#include "kanjidict.h"
#include <QByteArray>
#include <QString>
#include <QVector>

/**
 * @brief Index entry from the WNN dictionary index file (wnn.dix)
 *
 * Each entry maps a 3-byte compressed kana key to an offset in wnn.dat.
 * Keys have the 0x80 bit set on each byte. The index is sorted to allow
 * binary search.
 */
#define WNN_INDEX_KEY_LEN 4  // 3 kana bytes + null terminator

struct WnnIndex {
  unsigned char key[WNN_INDEX_KEY_LEN];  // Compressed kana key (3 bytes + NUL)
  qint32 offset;                          // Byte offset into wnn.dat
};

/**
 * @brief WNN kana-to-kanji conversion dictionary
 *
 * Loads the binary WNN dictionary files used by JWPce/JWPxp for
 * kana-to-kanji conversion.  This dictionary is specifically designed
 * for input method conversion and handles verb conjugation endings
 * (godan, ichidan, i-adjective) that general-purpose dictionaries
 * like EDICT do not support.
 *
 * File formats:
 *   wnn.dix — sorted array of WnnIndex structs (binary search index)
 *   wnn.dat — text-based conversion data:
 *             <key><ending><kanji1>/<kanji2>/...\n
 *
 * The conversion process:
 *   1. Convert Unicode hiragana to compressed key bytes
 *   2. Binary-search the index for the approximate data offset
 *   3. Scan data lines for exact and variable-ending matches
 *   4. Build candidate list, append original kana, filter duplicates
 */
class WnnDictionary : public KanjiDictionary {
public:
  WnnDictionary();
  ~WnnDictionary() override;

  /**
   * @brief Load dictionary from WNN data and index files
   * @param datPath Path to wnn.dat (conversion data)
   * @param dixPath Path to wnn.dix (index file)
   * @return true if both files loaded successfully
   */
  bool loadFromFiles(const QString &datPath, const QString &dixPath);

  /**
   * @brief Check whether the dictionary is loaded and ready
   */
  bool isLoaded() const { return m_loaded; }

  // KanjiDictionary interface
  QVector<DictionaryEntry> lookup(const QString &kana) override;
  QString name() const override { return "WNN Dictionary"; }

private:
  //--- Key conversion ---

  /**
   * @brief Convert a Unicode hiragana string to WNN key bytes
   *
   * Each hiragana character is mapped to its JIS low byte with
   * the 0x80 bit set.  This matches the key format used in the
   * WNN dictionary files.
   *
   * @param kana Hiragana string
   * @return Compressed key bytes, empty on invalid input
   */
  QByteArray kanaToKey(const QString &kana) const;

  /**
   * @brief Get the ASCII romaji consonant for a hiragana character
   *
   * Used to determine godan verb endings.
   * E.g., く → 'k', す → 's', む → 'm', etc.
   *
   * @param ch Unicode hiragana character
   * @return ASCII consonant character, or 0 if not a godan ending
   */
  char kanaToAsciiEnding(QChar ch) const;

  //--- Index search ---

  /**
   * @brief Binary search the index for the closest matching key
   * @param key Compressed key bytes
   * @return Index position (0..m_indexCount-1), or -1 if empty
   */
  int binarySearch(const unsigned char *key) const;

  /**
   * @brief Compare a key against an index entry
   * @return >0 if key > index[id], 0 if equal, <0 if key < index[id]
   */
  int indexCompare(const unsigned char *key, int id) const;

  //--- Dictionary search ---

  /**
   * @brief Search dictionary data starting from an index offset
   *
   * Scans lines in the data buffer starting from the index-derived offset.
   * For each matching key, extracts kanji candidates. Handles variable
   * verb endings via the ending code in each dictionary entry.
   *
   * @param key Compressed kana key
   * @param endKana The last kana character for verb ending matching (0 for exact)
   * @param startOffset Byte offset into data to begin searching
   * @param sorted Whether the data is sorted (can early-exit)
   * @param[out] candidates Accumulated candidate list
   * @param[out] isMore Set true if longer keys exist in the dictionary
   */
  void searchDict(const unsigned char *key, QChar endKana,
                  int startOffset, bool sorted,
                  QVector<DictionaryEntry> &candidates,
                  bool &isMore) const;

  /**
   * @brief Compare dictionary key against search key
   * @param dictKey Key from dictionary line (tab-terminated)
   * @param searchKey User's search key (null-terminated)
   * @param hasEnding Whether we are doing a variable-ending search
   * @return 0 for match, positive if dict > search, negative if dict < search
   */
  static int compareKeys(const unsigned char *dictKey,
                         const unsigned char *searchKey,
                         bool hasEnding);

  /**
   * @brief Test if a dictionary line key is a prefix of the search key
   *
   * Used to detect that adding more kana could produce valid conversions.
   */
  static bool isKeyPrefix(const unsigned char *dictKey,
                          const unsigned char *searchKey);

  /**
   * @brief Test whether a dictionary ending matches the user's verb ending
   * @param dictEnding Ending code from dictionary ('*', 'k', 'g', '1', 'i', etc.)
   * @param userEnding ASCII consonant from user's last kana
   * @param lastKana The actual last kana character (for tsu/n/wa distinction)
   * @return true if the endings match
   */
  static bool testEndings(char dictEnding, char userEnding, QChar lastKana);

  /**
   * @brief Decode a JIS-encoded kanji from WNN data bytes
   *
   * WNN stores kanji as 2 bytes with 0x80 set.  This converts
   * to a Unicode QChar by stripping the 0x80 bits and looking up
   * the JIS-to-Unicode mapping.
   *
   * @param hi High byte (with 0x80 set)
   * @param lo Low byte (with 0x80 set)
   * @return Unicode character
   */
  QChar decodeWnnKanji(unsigned char hi, unsigned char lo) const;

  /**
   * @brief Remove duplicate candidates from the list
   */
  void filterDuplicates(QVector<DictionaryEntry> &candidates) const;

  //--- Data ---
  QByteArray m_data;      // Contents of wnn.dat (loaded into memory)
  WnnIndex  *m_index;     // Array of index entries from wnn.dix
  int        m_indexCount; // Number of entries in index
  bool       m_loaded;
};

#endif // WNNDICT_H
