//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Bar Toolbar                               //
//                                                                   //
//  Horizontal bar (ported from JWPce's KANJI_bar) that displays     //
//  kanji conversion candidates during kana-to-kanji conversion,     //
//  and quick-access recently used kanji when idle.                  //
//                                                                   //
//===================================================================//

#ifndef KANJIBAR_H
#define KANJIBAR_H

#include "kanjidict.h"
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QStringList>
#include <QToolBar>
#include <QToolButton>
#include <QVector>

class QHBoxLayout;

/**
 * @brief Horizontal Kanji Bar toolbar
 *
 * Dual-mode horizontal bar:
 *   1. Conversion mode: displays all kanji candidates for the active
 *      kana-to-kanji conversion with prev/next navigation, active
 *      highlight, tooltips (reading + meaning), and commit/cancel buttons.
 *   2. Idle mode: displays recently converted or inserted kanji/words
 *      for one-click re-insertion into the document.
 */
class KanjiBar : public QToolBar {
  Q_OBJECT

public:
  explicit KanjiBar(QWidget *parent = nullptr);
  ~KanjiBar() override;

  /**
   * @brief Switch to conversion mode and show candidates for a kana string
   */
  void showCandidates(const QString &kana,
                      const QVector<DictionaryEntry> &candidates,
                      int selectedIndex = 0);

  /**
   * @brief Update which candidate button is highlighted
   */
  void setSelectedIndex(int index);

  /**
   * @brief Return to idle mode (shows recent kanji)
   */
  void clearConversion();

  /**
   * @brief Record a kanji/word in the recent kanji list
   */
  void addRecentKanji(const QString &text);

  /**
   * @brief Clear all recent kanji history
   */
  void clearRecent();

  /**
   * @brief Load / save recent kanji history via QSettings
   */
  void loadRecent();
  void saveRecent() const;

signals:
  void candidateSelected(int index);
  void prevCandidateRequested();
  void nextCandidateRequested();
  void commitRequested();
  void cancelRequested();
  void kanjiInsertRequested(const QString &text);

private slots:
  void onPrevClicked();
  void onNextClicked();
  void onClearRecentClicked();

private:
  void setupUi();
  void rebuildStrip();
  void updateHighlight();
  void ensureSelectedVisible();

  bool m_converting;
  QString m_currentKana;
  QVector<DictionaryEntry> m_candidates;
  int m_selectedIndex;
  QStringList m_recentKanji;

  QLabel *m_modeLabel;
  QToolButton *m_prevBtn;
  QToolButton *m_nextBtn;
  QScrollArea *m_scrollArea;
  QWidget *m_stripWidget;
  QHBoxLayout *m_stripLayout;
  QLabel *m_countLabel;
  QToolButton *m_commitBtn;
  QToolButton *m_cancelBtn;
  QToolButton *m_clearRecentBtn;

  QVector<QPushButton *> m_buttons;

  static const int MAX_RECENT = 24;
};

#endif // KANJIBAR_H
