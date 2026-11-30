//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Radical Lookup Dialog                          //
//                                                                   //
//  Allows the user to look up kanji by selecting radicals          //
//  (bushu).  The 214 Kangxi radicals are displayed in a grid       //
//  organized by stroke count.  Selecting one or more radicals      //
//  filters the kanji database to show only characters that         //
//  contain those radicals.  Double-clicking a result inserts       //
//  it into the editor.                                              //
//                                                                   //
//===================================================================//

#ifndef RADICALLOOKUP_H
#define RADICALLOOKUP_H

#include "kanjinfodata.h"
#include <QChar>
#include <QDialog>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSet>
#include <QSpinBox>
#include <QTableWidget>
#include <QVector>

/**
 * @brief Radical Lookup dialog
 *
 * Presents the 214 Kangxi radicals grouped by stroke count.
 * The user selects radicals to filter kanji; matching characters
 * are shown in a results grid.  Double-click inserts into the editor.
 *
 * Data comes from KanjiInfoData (kanjinfo.dat), which stores
 * the Nelson radical number (bushu) and stroke count for every
 * JIS kanji.
 */
class RadicalLookup : public QDialog {
  Q_OBJECT

public:
  explicit RadicalLookup(KanjiInfoData *infoData, QWidget *parent = nullptr);
  ~RadicalLookup() override;

signals:
  /**
   * @brief Emitted when user double-clicks a kanji to insert it
   */
  void kanjiSelected(QChar ch);

private slots:
  void onRadicalClicked(int row, int col);
  void onResultDoubleClicked(int row, int col);
  void onResultClicked(int row, int col);
  void onClearClicked();
  void onStrokeFilterChanged(int value);
  void updateResults();

private:
  void setupUI();
  void buildRadicalTable();
  void buildKanjiIndex();
  void highlightSelectedRadicals();

  // --- Data ---
  KanjiInfoData *m_infoData;  // Not owned

  // Index: radical number → list of kanji (Unicode code points)
  QVector<QVector<ushort>> m_radicalToKanji;  // Index 0 unused; 1–214

  // Stroke count for each radical (by number, 1–214)
  QVector<int> m_radicalStrokes;

  // Currently selected radical numbers
  QSet<int> m_selectedRadicals;

  // --- UI ---
  QTableWidget *m_radicalTable;
  QTableWidget *m_resultTable;
  QLabel       *m_statusLabel;
  QLabel       *m_kanjiPreview;
  QLabel       *m_kanjiInfoLabel;
  QSpinBox     *m_strokeFilter;
  QPushButton  *m_clearBtn;
  QPushButton  *m_insertBtn;

  static const int RAD_COLS = 12;
  static const int RES_COLS = 16;
};

#endif // RADICALLOOKUP_H
