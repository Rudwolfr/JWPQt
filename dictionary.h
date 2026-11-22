//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Simple Built-in Dictionary                     //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Provides a small hardcoded dictionary with common Japanese      //
//  words for kana-kanji conversion.                                 //
//                                                                   //
//===================================================================//

#ifndef DICTIONARY_H
#define DICTIONARY_H

#include "kanjidict.h"
#include <QHash>

/**
 * @brief Simple built-in dictionary with common Japanese words
 *
 * Contains a hardcoded set of ~100-200 common Japanese words
 * for kana-to-kanji conversion. Fast O(1) lookup with no file I/O.
 */
class Dictionary : public KanjiDictionary {
public:
  Dictionary();
  ~Dictionary() override;

  QVector<DictionaryEntry> lookup(const QString &kana) override;
  QString name() const override { return "Simple Dictionary"; }

private:
  void initializeDictionary();
  void addEntry(const QString &kana, const QString &kanji,
                const QString &meaning, int frequency = 999);

  // Dictionary storage: kana reading -> list of entries
  QHash<QString, QVector<DictionaryEntry>> m_entries;
};

#endif // DICTIONARY_H
