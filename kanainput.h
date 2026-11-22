//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kana Input Conversion                          //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  This module handles romaji to hiragana/katakana conversion      //
//  for Japanese text input.                                        //
//                                                                   //
//===================================================================//

#ifndef KANAINPUT_H
#define KANAINPUT_H

#include <QHash>
#include <QString>

/**
 * @brief Romaji to Kana conversion utility class
 *
 * Provides static methods to convert romaji (Roman alphabet) input
 * into Japanese hiragana or katakana characters. Handles special
 * cases like small tsu, n-character, and long vowels.
 */
class KanaInput {
public:
  /**
   * @brief Convert romaji string to hiragana
   * @param romaji Input romaji string
   * @param partialOk If true, allow partial matches at end of string
   * @return Converted hiragana string
   */
  static QString convertToHiragana(const QString &romaji,
                                   bool partialOk = false);

  /**
   * @brief Convert romaji string to katakana
   * @param romaji Input romaji string
   * @param partialOk If true, allow partial matches at end of string
   * @return Converted katakana string
   */
  static QString convertToKatakana(const QString &romaji,
                                   bool partialOk = false);

  /**
   * @brief Check if a string is a valid romaji prefix
   * @param romaji String to check
   * @return true if string could be the start of a valid romaji sequence
   */
  static bool isValidPrefix(const QString &romaji);

private:
  // Conversion tables
  static const QHash<QString, QString> &hiraganaTable();
  static const QHash<QString, QString> &katakanaTable();

  // Internal conversion helper
  static QString convert(const QString &romaji,
                         const QHash<QString, QString> &table, bool partialOk);

  // Special character handling
  static bool handleSpecialCases(const QString &romaji, QString &output,
                                 const QHash<QString, QString> &table,
                                 int &pos);
};

#endif // KANAINPUT_H
