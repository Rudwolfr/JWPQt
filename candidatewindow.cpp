#include "candidatewindow.h"
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

CandidateWindow::CandidateWindow(QWidget *parent)
    : QWidget(parent, Qt::Popup | Qt::FramelessWindowHint), m_selectedIndex(0),
      m_itemHeight(24), m_maxWidth(200) {
  // Set window properties
  setAttribute(Qt::WA_ShowWithoutActivating);
  setFocusPolicy(Qt::NoFocus);

  // Set default size
  resize(m_maxWidth, m_itemHeight);
}

CandidateWindow::~CandidateWindow() {}

/**
 * @brief Show candidates at specified position
 */
void CandidateWindow::showCandidates(const QVector<DictionaryEntry> &candidates,
                                     const QPoint &position) {
  m_candidates = candidates;
  m_selectedIndex = 0;

  if (m_candidates.isEmpty()) {
    hide();
    return;
  }

  updateSize();
  move(position);
  show();
  raise();
}

/**
 * @brief Hide the candidate window
 */
void CandidateWindow::hideCandidates() {
  hide();
  m_candidates.clear();
  m_selectedIndex = 0;
}

/**
 * @brief Set the selected candidate index
 */
void CandidateWindow::setSelectedIndex(int index) {
  if (index >= 0 && index < m_candidates.size()) {
    m_selectedIndex = index;
    update();
  }
}

/**
 * @brief Get candidate at index
 */
DictionaryEntry CandidateWindow::candidateAt(int index) const {
  if (index >= 0 && index < m_candidates.size()) {
    return m_candidates[index];
  }
  return DictionaryEntry();
}

/**
 * @brief Update window size based on candidates
 */
void CandidateWindow::updateSize() {
  if (m_candidates.isEmpty()) {
    return;
  }

  // Calculate required width
  QFontMetrics metrics(font());
  int maxWidth = 100;

  for (int i = 0; i < qMin(9, m_candidates.size()); i++) {
    const DictionaryEntry &entry = m_candidates[i];
    QString text =
        QString("%1. %2 (%3)").arg(i + 1).arg(entry.kanji).arg(entry.meaning);
    int width = metrics.horizontalAdvance(text) + 20; // Add padding
    maxWidth = qMax(maxWidth, width);
  }

  m_maxWidth = maxWidth;

  // Calculate height (show up to 9 candidates)
  int numToShow = qMin(9, m_candidates.size());
  int height = numToShow * m_itemHeight + 4; // Add some padding

  resize(m_maxWidth, height);
}

/**
 * @brief Get candidate index at Y coordinate
 */
int CandidateWindow::candidateIndexAtY(int y) const {
  int index = (y - 2) / m_itemHeight;
  if (index >= 0 && index < qMin(9, m_candidates.size())) {
    return index;
  }
  return -1;
}

/**
 * @brief Paint the candidate window
 */
void CandidateWindow::paintEvent(QPaintEvent *event) {
  Q_UNUSED(event);

  QPainter painter(this);

  // Draw background
  painter.fillRect(rect(), QColor(255, 255, 230)); // Light yellow background

  // Draw border
  painter.setPen(QPen(Qt::black, 1));
  painter.drawRect(rect().adjusted(0, 0, -1, -1));

  // Draw candidates (show up to 9)
  int numToShow = qMin(9, m_candidates.size());
  for (int i = 0; i < numToShow; i++) {
    QRect itemRect(2, 2 + i * m_itemHeight, width() - 4, m_itemHeight);

    // Highlight selected item
    if (i == m_selectedIndex) {
      painter.fillRect(itemRect, QColor(180, 180, 255)); // Light blue highlight
    }

    // Draw text: "1. 今日 (today)"
    const DictionaryEntry &entry = m_candidates[i];
    QString text = QString("%1. %2").arg(i + 1).arg(entry.kanji);

    // Add meaning if it fits
    QString fullText =
        QString("%1. %2 (%3)").arg(i + 1).arg(entry.kanji).arg(entry.meaning);
    QFontMetrics metrics(font());
    if (metrics.horizontalAdvance(fullText) < width() - 10) {
      text = fullText;
    }

    painter.setPen(Qt::black);
    painter.drawText(itemRect, Qt::AlignLeft | Qt::AlignVCenter, text);
  }
}

/**
 * @brief Handle mouse press to select candidate
 */
void CandidateWindow::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    int index = candidateIndexAtY(event->pos().y());
    if (index >= 0) {
      emit candidateSelected(index);
      hideCandidates();
    }
  }
}

/**
 * @brief Handle keyboard input for selection
 */
void CandidateWindow::keyPressEvent(QKeyEvent *event) {
  // Number keys 1-9 select candidates
  if (event->key() >= Qt::Key_1 && event->key() <= Qt::Key_9) {
    int index = event->key() - Qt::Key_1;
    if (index < m_candidates.size()) {
      emit candidateSelected(index);
      hideCandidates();
      return;
    }
  }

  // Arrow keys navigate
  switch (event->key()) {
  case Qt::Key_Down:
    if (m_selectedIndex < qMin(9, m_candidates.size()) - 1) {
      m_selectedIndex++;
      update();
    }
    break;

  case Qt::Key_Up:
    if (m_selectedIndex > 0) {
      m_selectedIndex--;
      update();
    }
    break;

  case Qt::Key_Return:
  case Qt::Key_Enter:
  case Qt::Key_Space:
    emit candidateSelected(m_selectedIndex);
    hideCandidates();
    break;

  case Qt::Key_Escape:
    emit selectionCancelled();
    hideCandidates();
    break;

  default:
    QWidget::keyPressEvent(event);
    break;
  }
}
