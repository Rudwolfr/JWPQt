//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - EDICT Dictionary                               //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Loads and searches the EDICT Japanese-English dictionary.       //
//  EDICT format: KANJI [reading] /meaning1/meaning2/.../           //
//                                                                   //
//===================================================================//

#ifndef EDICTDICTIONARY_H
#define EDICTDICTIONARY_H

#include "kanjidict.h"
#include <QHash>
#include <QString>
#include <QVector>

/**
 * @brief Full EDICT file-based dictionary
 *
 * Parses and searches the EDICT Japanese-English dictionary file.
 * Entries are indexed by kana reading for fast lookup.
 * Falls back gracefully if the file is not found.
 */
class EdictDictionary : public KanjiDictionary {
public:
  EdictDictionary();
  ~EdictDictionary() override;

  /**
   * @brief Load dictionary from EDICT file
   * @param filepath Path to the EDICT file
   * @return true if file was loaded successfully
   */
  bool loadFromFile(const QString &filepath);

  /**
   * @brief Check whether the dictionary is loaded
   */
  bool isLoaded() const { return m_loaded; }

  /**
   * @brief Number of entries loaded
   */
  int entryCount() const { return m_entryCount; }

  /// Search matching mode
  enum SearchMode {
    SEARCH_CONTAINS = 0,  ///< Substring match (default)
    SEARCH_BEGINS_WITH,   ///< Match at start of field
    SEARCH_ENDS_WITH,     ///< Match at end of field
    SEARCH_EXACT          ///< Exact field match only
  };

  /**
   * @brief General-purpose search across all fields
   * @param query Japanese text (kanji/kana) or English word to search for
   * @param mode  Search matching mode (contains, begins with, etc.)
   * @param maxResults Maximum number of results to return (0 = unlimited)
   * @return Matching entries sorted by relevance
   *
   * Searches kanji headwords, kana readings, and English meanings.
   * Used by the DictionaryLookup panel for interactive dictionary search.
   */
  QVector<DictionaryEntry> search(const QString &query,
                                   SearchMode mode = SEARCH_CONTAINS,
                                   int maxResults = 200);

  // KanjiDictionary interface
  QVector<DictionaryEntry> lookup(const QString &kana) override;
  QString name() const override { return "EDICT Dictionary"; }

private:
  void parseEdictLine(const QString &line);

  // Main index: kana reading -> list of entries
  QHash<QString, QVector<DictionaryEntry>> m_entries;

  bool m_loaded;
  int m_entryCount;
};

#endif // EDICTDICTIONARY_H
