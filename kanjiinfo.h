//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Information Panel                        //
//                                                                   //
//  A dock widget that shows detailed character information from     //
//  the kanjinfo.dat binary database (radical, strokes, grade,      //
//  dictionary references, readings, meanings) for the kanji        //
//  character at or near the cursor position.                       //
//                                                                   //
//  Ported from jwp_info.h/.cpp by Glenn Rosenthal.                 //
//                                                                   //
//===================================================================//

#ifndef KANJIINFO_H
#define KANJIINFO_H

#include "kanjidict.h"
#include "kanjinfodata.h"
#include <QDockWidget>
#include <QLabel>
#include <QListWidget>
#include <QMouseEvent>
#include <QPushButton>
#include <QScrollArea>

/**
 * @brief A QLabel that emits doubleClicked() on mouse double-click
 */
class ClickableLabel : public QLabel {
  Q_OBJECT
public:
  using QLabel::QLabel;
signals:
  void doubleClicked();
protected:
  void mouseDoubleClickEvent(QMouseEvent *event) override {
    Q_UNUSED(event);
    emit doubleClicked();
  }
};

/**
 * @brief Kanji Information dock widget
 *
 * Displays detailed character information from the kanjinfo.dat
 * database: radical (bushu), stroke count, grade, SKIP code,
 * dictionary references, readings, and meanings.
 */
class KanjiInfo : public QDockWidget {
  Q_OBJECT

public:
  explicit KanjiInfo(QWidget *parent = nullptr);
  ~KanjiInfo() override;

  /**
   * @brief Load the kanjinfo.dat binary database
   * @param path  Absolute path to kanjinfo.dat
   * @return true if loaded successfully
   */
  bool loadInfoFile(const QString &path);

  /**
   * @brief Display information for a character
   * @param ch    The character to look up
   * @param dict  Dictionary to search (may be nullptr, used as fallback)
   */
  void showKanji(QChar ch, KanjiDictionary *dict);

  /**
   * @brief Clear all displayed info
   */
  void clear();

  /**
   * @brief Access the internal KanjiInfoData (for MoreInfoDialog)
   * @return Pointer to KanjiInfoData (may be nullptr if not loaded)
   */
  KanjiInfoData *infoData() const { return m_infoData; }

signals:
  /**
   * @brief Emitted when the user clicks the "More Info…" button
   */
  void moreInfoRequested();

  /**
   * @brief Emitted when the user double-clicks the big kanji or a reading
   * @param text  The text to insert into the editor
   */
  void insertKanjiRequested(const QString &text);

private slots:
  void onClipboardClicked();
  void onReadingsDoubleClicked(QListWidgetItem *item);

private:
  void setupUI();
  void showKanjiFromDatabase(QChar ch, const KanjiInfoRecord &rec);
  void showKanaInfo(QChar ch);
  void showBasicInfo(QChar ch, KanjiDictionary *dict);
  void showGreekCyrillicInfo(QChar ch);

  // Data source
  KanjiInfoData *m_infoData;

  // The last dictionary pointer passed to showKanji (for clipboard use)
  KanjiDictionary *m_lastDict;

  // --- UI Widgets ---

  // Large kanji display (clickable for insert)
  ClickableLabel *m_charLabel;

  // Clipboard button
  QPushButton *m_clipboardBtn;

  // Code points
  QLabel *m_jisLabel;
  QLabel *m_sjisLabel;
  QLabel *m_unicodeLabel;

  // Character type
  QLabel *m_typeLabel;

  // Fixed kanji info
  QLabel *m_bushuLabel;
  QLabel *m_strokesLabel;
  QLabel *m_gradeLabel;

  // Dictionary references
  QLabel *m_nelsonLabel;
  QLabel *m_halpernLabel;
  QLabel *m_skipLabel;

  // Extended references (shown in a scrollable area)
  QLabel *m_morohashiLabel;
  QLabel *m_spahnLabel;
  QLabel *m_fourCornersLabel;
  QLabel *m_freqLabel;

  // Readings and meanings list
  QListWidget *m_readingsList;

  // Hint when no char selected
  QLabel *m_hintLabel;

  // Scroll area for the content
  QScrollArea *m_scrollArea;

  // More Info button
  QPushButton *m_moreInfoBtn;
};

#endif // KANJIINFO_H
