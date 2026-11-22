#include "dictionary.h"
#include <algorithm>

Dictionary::Dictionary() { initializeDictionary(); }

Dictionary::~Dictionary() {}

/**
 * @brief Look up kanji candidates for a kana reading
 */
QVector<DictionaryEntry> Dictionary::lookup(const QString &kana) {
  if (m_entries.contains(kana)) {
    QVector<DictionaryEntry> results = m_entries[kana];

    // Sort by frequency (lower number = more common)
    std::sort(results.begin(), results.end(),
              [](const DictionaryEntry &a, const DictionaryEntry &b) {
                return a.frequency < b.frequency;
              });

    return results;
  }

  return QVector<DictionaryEntry>();
}

/**
 * @brief Add an entry to the dictionary
 */
void Dictionary::addEntry(const QString &kana, const QString &kanji,
                                const QString &meaning, int frequency) {
  DictionaryEntry entry(kanji, kana, meaning, frequency);
  m_entries[kana].append(entry);
}

/**
 * @brief Initialize the built-in dictionary with common words
 *
 * Contains ~100 most common Japanese words organized by category.
 */
void Dictionary::initializeDictionary() {
  // Greetings and common phrases
  addEntry("こんにちは", "今日は", "hello/good day", 1);
  addEntry("さよう", "左様", "goodbye", 50);
  addEntry("ありがとう", "有難う", "thank you", 2);
  addEntry("すみません", "済みません", "excuse me/sorry", 5);

  // Time words
  addEntry("きょう", "今日", "today", 3);
  addEntry("あした", "明日", "tomorrow", 10);
  addEntry("きのう", "昨日", "yesterday", 15);
  addEntry("いま", "今", "now", 8);
  addEntry("とき", "時", "time/when", 20);

  // People
  addEntry("わたし", "私", "I/me", 4);
  addEntry("あなた", "貴方", "you", 12);
  addEntry("あなた", "貴女", "you (female)", 25);
  addEntry("かれ", "彼", "he", 18);
  addEntry("かのじょ", "彼女", "she", 22);

  // Education
  addEntry("がっこう", "学校", "school", 6);
  addEntry("せんせい", "先生", "teacher", 7);
  addEntry("せいと", "生徒", "student", 16);
  addEntry("べんきょう", "勉強", "study", 11);
  addEntry("しけん", "試験", "exam/test", 30);

  // Places
  addEntry("にほん", "日本", "Japan", 9);
  addEntry("とうきょう", "東京", "Tokyo", 14);
  addEntry("おおさか", "大阪", "Osaka", 35);
  addEntry("きょうと", "京都", "Kyoto", 28);
  addEntry("いえ", "家", "house/home", 13);
  addEntry("みせ", "店", "store/shop", 24);

  // Language and writing
  addEntry("かんじ", "漢字", "kanji", 17);
  addEntry("ひらがな", "平仮名", "hiragana", 40);
  addEntry("かたかな", "片仮名", "katakana", 45);
  addEntry("にほんご", "日本語", "Japanese language", 19);
  addEntry("えいご", "英語", "English language", 23);
  addEntry("ことば", "言葉", "word/language", 26);

  // Actions
  addEntry("いく", "行く", "to go", 21);
  addEntry("くる", "来る", "to come", 27);
  addEntry("みる", "見る", "to see/watch", 29);
  addEntry("よむ", "読む", "to read", 31);
  addEntry("かく", "書く", "to write", 32);
  addEntry("たべる", "食べる", "to eat", 33);
  addEntry("のむ", "飲む", "to drink", 34);

  // Numbers (can appear in kanji)
  addEntry("ひとつ", "一つ", "one (thing)", 36);
  addEntry("ふたつ", "二つ", "two (things)", 37);
  addEntry("みっつ", "三つ", "three (things)", 38);
  addEntry("いち", "一", "one", 39);
  addEntry("に", "二", "two", 41);
  addEntry("さん", "三", "three", 42);
  addEntry("よん", "四", "four", 43);
  addEntry("ご", "五", "five", 44);

  // Common adjectives
  addEntry("おおきい", "大きい", "big", 46);
  addEntry("ちいさい", "小さい", "small", 47);
  addEntry("あたらしい", "新しい", "new", 48);
  addEntry("ふるい", "古い", "old", 49);
  addEntry("たかい", "高い", "high/expensive", 51);
  addEntry("やすい", "安い", "cheap", 52);
  addEntry("いい", "良い", "good", 53);
  addEntry("わるい", "悪い", "bad", 54);

  // Family
  addEntry("ちち", "父", "father", 55);
  addEntry("はは", "母", "mother", 56);
  addEntry("あに", "兄", "older brother", 57);
  addEntry("あね", "姉", "older sister", 58);
  addEntry("おとうと", "弟", "younger brother", 59);
  addEntry("いもうと", "妹", "younger sister", 60);

  // Nature and weather
  addEntry("やま", "山", "mountain", 61);
  addEntry("かわ", "川", "river", 62);
  addEntry("うみ", "海", "sea/ocean", 63);
  addEntry("そら", "空", "sky", 64);
  addEntry("あめ", "雨", "rain", 65);
  addEntry("ゆき", "雪", "snow", 66);

  // Common nouns
  addEntry("ひと", "人", "person", 67);
  addEntry("もの", "物", "thing", 68);
  addEntry("こと", "事", "matter/thing", 69);
  addEntry("て", "手", "hand", 70);
  addEntry("あし", "足", "foot/leg", 71);
  addEntry("め", "目", "eye", 72);
  addEntry("くち", "口", "mouth", 73);
  addEntry("こころ", "心", "heart/mind", 74);

  // Directions
  addEntry("ひがし", "東", "east", 75);
  addEntry("にし", "西", "west", 76);
  addEntry("みなみ", "南", "south", 77);
  addEntry("きた", "北", "north", 78);
  addEntry("みぎ", "右", "right", 79);
  addEntry("ひだり", "左", "left", 80);

  // Common verbs (various forms)
  addEntry("する", "為る", "to do", 81);
  addEntry("ある", "有る", "to exist (inanimate)", 82);
  addEntry("いる", "居る", "to exist (animate)", 83);
  addEntry("おもう", "思う", "to think", 84);
  addEntry("しる", "知る", "to know", 85);

  // Work and business
  addEntry("かいしゃ", "会社", "company", 86);
  addEntry("しごと", "仕事", "work/job", 87);
  addEntry("おかね", "お金", "money", 88);

  // More common words
  addEntry("とも", "友", "friend", 89);
  addEntry("ともだち", "友達", "friend", 90);
  addEntry("なまえ", "名前", "name", 91);
  addEntry("ねん", "年", "year", 92);
  addEntry("つき", "月", "month/moon", 93);
  addEntry("ひ", "日", "day/sun", 94);
  addEntry("ほん", "本", "book", 95);
  addEntry("くに", "国", "country", 96);
  addEntry("ぶん", "文", "sentence/text", 97);
  addEntry("もん", "門", "gate", 98);
  addEntry("でんわ", "電話", "telephone", 99);
  addEntry("しゃしん", "写真", "photograph", 100);
}
