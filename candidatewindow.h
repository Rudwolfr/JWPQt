//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Candidate Selection Window                     //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Popup window for displaying and selecting kanji conversion      //
//  candidates.                                                       //
//                                                                   //
//===================================================================//

#ifndef CANDIDATEWINDOW_H
#define CANDIDATEWINDOW_H

#include "kanjidict.h"
#include <QVector>
#include <QWidget>

/**
 * @brief Popup window for kanji candidate selection
 *
 * Displays a list of kanji candidates with numbers for selection.
 * Users can select via keyboard (numbers 1-9) or mouse click.
 */
class CandidateWindow : public QWidget {
  Q_OBJECT

public:
  explicit CandidateWindow(QWidget *parent = nullptr);
  ~CandidateWindow() override;

  /**
   * @brief Show candidates at specified position
   * @param candidates List of dictionary entries to display
   * @param position Screen position to show window (below cursor)
   */
  void showCandidates(const QVector<DictionaryEntry> &candidates,
                      const QPoint &position);

  /**
   * @brief Hide the candidate window
   */
  void hideCandidates();

  /**
   * @brief Get the currently selected candidate index
   */
  int selectedIndex() const { return m_selectedIndex; }

  /**
   * @brief Set the selected candidate index
   */
  void setSelectedIndex(int index);

  /**
   * @brief Get the number of candidates
   */
  int candidateCount() const { return m_candidates.size(); }

  /**
   * @brief Get candidate at index
   */
  DictionaryEntry candidateAt(int index) const;

signals:
  /**
   * @brief Emitted when user selects a candidate
   * @param index Index of selected candidate
   */
  void candidateSelected(int index);

  /**
   * @brief Emitted when user cancels selection
   */
  void selectionCancelled();

protected:
  void paintEvent(QPaintEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;

private:
  void updateSize();
  int candidateIndexAtY(int y) const;

  QVector<DictionaryEntry> m_candidates;
  int m_selectedIndex;
  int m_itemHeight;
  int m_maxWidth;
};

#endif // CANDIDATEWINDOW_H
