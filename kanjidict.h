//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Dictionary Interface                     //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  This module defines the interface for kana-kanji conversion     //
//  dictionary lookup.                                               //
//                                                                   //
//===================================================================//

#ifndef KANJIDICT_H
#define KANJIDICT_H

#include <QString>
#include <QVector>

/**
 * @brief Dictionary entry structure
 *
 * Represents a single kanji/word entry with its reading and meaning.
 */
struct DictionaryEntry {
  QString kanji;   // Kanji form (e.g., "今日")
  QString reading; // Kana reading (e.g., "きょう")
  QString meaning; // English meaning (e.g., "today")
  int frequency;   // Usage frequency (lower = more common)

  DictionaryEntry() : frequency(999) {}

  DictionaryEntry(const QString &k, const QString &r, const QString &m,
                  int f = 999)
      : kanji(k), reading(r), meaning(m), frequency(f) {}
};

/**
 * @brief Abstract interface for kanji dictionaries
 *
 * Allows different dictionary implementations (simple, JMdict, etc.)
 * to be used interchangeably.
 */
class KanjiDictionary {
public:
  virtual ~KanjiDictionary() {}

  /**
   * @brief Look up kanji candidates for a kana reading
   * @param kana Hiragana or katakana reading to look up
   * @return Vector of matching dictionary entries, sorted by frequency
   */
  virtual QVector<DictionaryEntry> lookup(const QString &kana) = 0;

  /**
   * @brief Get dictionary name/type
   * @return Human-readable dictionary name
   */
  virtual QString name() const = 0;
};

#endif // KANJIDICT_H
