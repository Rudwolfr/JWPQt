#include "kanainput.h"
#include <QDebug>

//===================================================================
//
//  Romaji to Hiragana Conversion Table
//
//===================================================================

const QHash<QString, QString> &KanaInput::hiraganaTable() {
  static QHash<QString, QString> table = {
      // Vowels
      {"a", "あ"},
      {"i", "い"},
      {"u", "う"},
      {"e", "え"},
      {"o", "お"},

      // K row
      {"ka", "か"},
      {"ki", "き"},
      {"ku", "く"},
      {"ke", "け"},
      {"ko", "こ"},
      {"kya", "きゃ"},
      {"kyu", "きゅ"},
      {"kyo", "きょ"},

      // G row
      {"ga", "が"},
      {"gi", "ぎ"},
      {"gu", "ぐ"},
      {"ge", "げ"},
      {"go", "ご"},
      {"gya", "ぎゃ"},
      {"gyu", "ぎゅ"},
      {"gyo", "ぎょ"},

      // S row
      {"sa", "さ"},
      {"shi", "し"},
      {"su", "す"},
      {"se", "せ"},
      {"so", "そ"},
      {"sha", "しゃ"},
      {"shu", "しゅ"},
      {"sho", "しょ"},

      // Z row
      {"za", "ざ"},
      {"ji", "じ"},
      {"zu", "ず"},
      {"ze", "ぜ"},
      {"zo", "ぞ"},
      {"ja", "じゃ"},
      {"ju", "じゅ"},
      {"jo", "じょ"},

      // T row
      {"ta", "た"},
      {"chi", "ち"},
      {"tsu", "つ"},
      {"te", "て"},
      {"to", "と"},
      {"cha", "ちゃ"},
      {"chu", "ちゅ"},
      {"cho", "ちょ"},

      // D row
      {"da", "だ"},
      {"di", "ぢ"},
      {"du", "づ"},
      {"de", "で"},
      {"do", "ど"},

      // N row
      {"na", "な"},
      {"ni", "に"},
      {"nu", "ぬ"},
      {"ne", "ね"},
      {"no", "の"},
      {"nya", "にゃ"},
      {"nyu", "にゅ"},
      {"nyo", "にょ"},
      {"n", "ん"},

      // H row
      {"ha", "は"},
      {"hi", "ひ"},
      {"fu", "ふ"},
      {"he", "へ"},
      {"ho", "ほ"},
      {"hya", "ひゃ"},
      {"hyu", "ひゅ"},
      {"hyo", "ひょ"},

      // B row
      {"ba", "ば"},
      {"bi", "び"},
      {"bu", "ぶ"},
      {"be", "べ"},
      {"bo", "ぼ"},
      {"bya", "びゃ"},
      {"byu", "びゅ"},
      {"byo", "びょ"},

      // P row
      {"pa", "ぱ"},
      {"pi", "ぴ"},
      {"pu", "ぷ"},
      {"pe", "ぺ"},
      {"po", "ぽ"},
      {"pya", "ぴゃ"},
      {"pyu", "ぴゅ"},
      {"pyo", "ぴょ"},

      // M row
      {"ma", "ま"},
      {"mi", "み"},
      {"mu", "む"},
      {"me", "め"},
      {"mo", "も"},
      {"mya", "みゃ"},
      {"myu", "みゅ"},
      {"myo", "みょ"},

      // Y row
      {"ya", "や"},
      {"yu", "ゆ"},
      {"yo", "よ"},

      // R row
      {"ra", "ら"},
      {"ri", "り"},
      {"ru", "る"},
      {"re", "れ"},
      {"ro", "ろ"},
      {"rya", "りゃ"},
      {"ryu", "りゅ"},
      {"ryo", "りょ"},

      // W row
      {"wa", "わ"},
      {"wi", "ゐ"},
      {"we", "ゑ"},
      {"wo", "を"},

      // Special
      {"nn", "ん"},

      // Long vowels sometimes written with macrons
      {"uu", "う"},
      {"ou", "う"},
  };
  return table;
}

//===================================================================
//
//  Romaji to Katakana Conversion Table
//
//===================================================================

const QHash<QString, QString> &KanaInput::katakanaTable() {
  static QHash<QString, QString> table = {
      // Vowels
      {"a", "ア"},
      {"i", "イ"},
      {"u", "ウ"},
      {"e", "エ"},
      {"o", "オ"},

      // K row
      {"ka", "カ"},
      {"ki", "キ"},
      {"ku", "ク"},
      {"ke", "ケ"},
      {"ko", "コ"},
      {"kya", "キャ"},
      {"kyu", "キュ"},
      {"kyo", "キョ"},

      // G row
      {"ga", "ガ"},
      {"gi", "ギ"},
      {"gu", "グ"},
      {"ge", "ゲ"},
      {"go", "ゴ"},
      {"gya", "ギャ"},
      {"gyu", "ギュ"},
      {"gyo", "ギョ"},

      // S row
      {"sa", "サ"},
      {"shi", "シ"},
      {"su", "ス"},
      {"se", "セ"},
      {"so", "ソ"},
      {"sha", "シャ"},
      {"shu", "シュ"},
      {"sho", "ショ"},

      // Z row
      {"za", "ザ"},
      {"ji", "ジ"},
      {"zu", "ズ"},
      {"ze", "ゼ"},
      {"zo", "ゾ"},
      {"ja", "ジャ"},
      {"ju", "ジュ"},
      {"jo", "ジョ"},

      // T row
      {"ta", "タ"},
      {"chi", "チ"},
      {"tsu", "ツ"},
      {"te", "テ"},
      {"to", "ト"},
      {"cha", "チャ"},
      {"chu", "チュ"},
      {"cho", "チョ"},

      // D row
      {"da", "ダ"},
      {"di", "ヂ"},
      {"du", "ヅ"},
      {"de", "デ"},
      {"do", "ド"},

      // N row
      {"na", "ナ"},
      {"ni", "ニ"},
      {"nu", "ヌ"},
      {"ne", "ネ"},
      {"no", "ノ"},
      {"nya", "ニャ"},
      {"nyu", "ニュ"},
      {"nyo", "ニョ"},
      {"n", "ン"},

      // H row
      {"ha", "ハ"},
      {"hi", "ヒ"},
      {"fu", "フ"},
      {"he", "ヘ"},
      {"ho", "ホ"},
      {"hya", "ヒャ"},
      {"hyu", "ヒュ"},
      {"hyo", "ヒョ"},

      // B row
      {"ba", "バ"},
      {"bi", "ビ"},
      {"bu", "ブ"},
      {"be", "ベ"},
      {"bo", "ボ"},
      {"bya", "ビャ"},
      {"byu", "ビュ"},
      {"byo", "ビョ"},

      // P row
      {"pa", "パ"},
      {"pi", "ピ"},
      {"pu", "プ"},
      {"pe", "ペ"},
      {"po", "ポ"},
      {"pya", "ピャ"},
      {"pyu", "ピュ"},
      {"pyo", "ピョ"},

      // M row
      {"ma", "マ"},
      {"mi", "ミ"},
      {"mu", "ム"},
      {"me", "メ"},
      {"mo", "モ"},
      {"mya", "ミャ"},
      {"myu", "ミュ"},
      {"myo", "ミョ"},

      // Y row
      {"ya", "ヤ"},
      {"yu", "ユ"},
      {"yo", "ヨ"},

      // R row
      {"ra", "ラ"},
      {"ri", "リ"},
      {"ru", "ル"},
      {"re", "レ"},
      {"ro", "ロ"},
      {"rya", "リャ"},
      {"ryu", "リュ"},
      {"ryo", "リョ"},

      // W row
      {"wa", "ワ"},
      {"wi", "ヰ"},
      {"we", "ヱ"},
      {"wo", "ヲ"},

      // Special
      {"nn", "ン"},

      // Long vowel mark in katakana
      {"uu", "ー"},
      {"ou", "ー"},
      {"ii", "ー"},
      {"ee", "ー"},
      {"aa", "ー"},
  };
  return table;
}

//===================================================================
//
//  Conversion Implementation
//
//===================================================================

/**
 * @brief Convert romaji to hiragana
 */
QString KanaInput::convertToHiragana(const QString &romaji, bool partialOk) {
  return convert(romaji, hiraganaTable(), partialOk);
}

/**
 * @brief Convert romaji to katakana
 */
QString KanaInput::convertToKatakana(const QString &romaji, bool partialOk) {
  return convert(romaji, katakanaTable(), partialOk);
}

/**
 * @brief Generic conversion function
 */
QString KanaInput::convert(const QString &romaji,
                           const QHash<QString, QString> &table,
                           bool partialOk) {
  if (romaji.isEmpty()) {
    return QString();
  }

  QString result;
  QString input = romaji.toLower();
  int pos = 0;

  while (pos < input.length()) {
    // Try to handle special cases first
    if (handleSpecialCases(input, result, table, pos)) {
      continue;
    }

    // Try longest match first (3 chars, then 2, then 1)
    bool matched = false;
    for (int len = 3; len >= 1; len--) {
      if (pos + len > input.length()) {
        continue;
      }

      QString substr = input.mid(pos, len);
      if (table.contains(substr)) {
        result += table[substr];
        pos += len;
        matched = true;
        break;
      }
    }

    // If no match and we're at the end with partialOk, keep the remaining
    // romaji
    if (!matched) {
      if (partialOk && pos >= input.length() - 2) {
        // Keep remaining characters unconverted
        result += input.mid(pos);
        break;
      } else {
        // Skip unknown character
        result += input[pos];
        pos++;
      }
    }
  }

  return result;
}

/**
 * @brief Handle special conversion cases
 * @return true if a special case was handled
 */
bool KanaInput::handleSpecialCases(const QString &romaji, QString &output,
                                   const QHash<QString, QString> &table,
                                   int &pos) {
  if (pos >= romaji.length()) {
    return false;
  }

  // Handle small tsu (っ/ッ) for double consonants
  // e.g., "kka" -> "っか", "tte" -> "って"
  if (pos + 2 < romaji.length()) {
    QChar current = romaji[pos];
    QChar next = romaji[pos + 1];

    // Check if we have a double consonant (not vowel or 'n')
    if (current == next && !QString("aeioun").contains(current.toLower())) {
      // Add small tsu
      if (table.contains("tsu")) {
        // Use small tsu from the table's script (hiragana っ or katakana ッ)
        QString tsu = table["tsu"];
        if (tsu == "つ") {
          output += "っ"; // Small hiragana tsu
        } else if (tsu == "ツ") {
          output += "ッ"; // Small katakana tsu
        }
        pos++; // Skip the first consonant
        return true;
      }
    }
  }

  // Handle 'n' before consonants -> ん/ン
  // But be careful: "na" should not become "んa"
  if (romaji[pos] == 'n' && pos + 1 < romaji.length()) {
    QChar nextChar = romaji[pos + 1];

    // 'n' becomes ん/ン if followed by consonant (not vowel or y)
    if (!QString("aeiou").contains(nextChar.toLower()) && nextChar != 'y') {
      if (table.contains("n")) {
        output += table["n"];
        pos++;
        return true;
      }
    }
  }

  return false;
}

/**
 * @brief Check if string is a valid romaji prefix
 */
bool KanaInput::isValidPrefix(const QString &romaji) {
  if (romaji.isEmpty()) {
    return true;
  }

  QString lower = romaji.toLower();

  // Check against both tables
  const auto &hTable = hiraganaTable();
  const auto &kTable = katakanaTable();

  // Check if any key starts with this prefix
  for (const QString &key : hTable.keys()) {
    if (key.startsWith(lower)) {
      return true;
    }
  }

  for (const QString &key : kTable.keys()) {
    if (key.startsWith(lower)) {
      return true;
    }
  }

  return false;
}
