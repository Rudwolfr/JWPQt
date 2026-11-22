//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Count Dialog                             //
//                                                                   //
//  Counts unique kanji (and other character types) in the current   //
//  document, sorted by frequency.  Ported from do_kanjicount()      //
//  in jwp_info.cpp by Glenn Rosenthal.                              //
//                                                                   //
//===================================================================//

#ifndef KANJICOUNTDIALOG_H
#define KANJICOUNTDIALOG_H

#include <QDialog>
#include <QMap>
#include <QPair>
#include <QString>
#include <QVector>

class KanjiInfoData;
class QCheckBox;
class QLabel;
class QListWidget;

//-------------------------------------------------------------------
//  Per-kanji count entry (mirrors original kanji_c struct)
//-------------------------------------------------------------------
struct KanjiCountEntry {
  QChar  kanji;       // The kanji character (Unicode)
  int    count;       // Number of occurrences
  QString on_yomi;    // On-yomi readings (joined)
  QString kun_yomi;   // Kun-yomi readings (joined)
  QString meanings;   // Meanings (joined)
};

//-------------------------------------------------------------------
//  Character statistics summary
//-------------------------------------------------------------------
struct CharStats {
  int total      = 0;
  int hiragana   = 0;
  int katakana   = 0;
  int kanji      = 0;
  int ascii      = 0;
  int fullwidth  = 0;  // JASCII in original
  int other      = 0;
  int uniqueKanji = 0;
};

//-------------------------------------------------------------------
//  Kanji Count Dialog
//-------------------------------------------------------------------
class KanjiCountDialog : public QDialog {
  Q_OBJECT

public:
  explicit KanjiCountDialog(const QString &documentText,
                            KanjiInfoData *infoData,
                            QWidget *parent = nullptr);

private slots:
  void performCount();
  void onItemDoubleClicked();

private:
  void setupUI();
  void classifyCharacter(QChar ch);
  void buildResults();

  // Input
  QString         m_documentText;
  KanjiInfoData  *m_infoData;

  // Counting state
  CharStats       m_stats;
  QMap<ushort, int> m_kanjiCounts;  // Unicode codepoint → count

  // Sorted result
  QVector<KanjiCountEntry> m_entries;

  // UI elements
  QListWidget *m_listWidget;
  QCheckBox   *m_chkFrequency;
  QCheckBox   *m_chkOnYomi;
  QCheckBox   *m_chkKunYomi;
  QCheckBox   *m_chkMeanings;
  QLabel      *m_lblTotal;
  QLabel      *m_lblKanji;
  QLabel      *m_lblHiragana;
  QLabel      *m_lblKatakana;
  QLabel      *m_lblAscii;
  QLabel      *m_lblFullwidth;
  QLabel      *m_lblOther;
  QLabel      *m_lblUniqueKanji;
};

#endif // KANJICOUNTDIALOG_H
