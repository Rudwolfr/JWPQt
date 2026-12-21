//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Bar Toolbar                               //
//                                                                   //
//===================================================================//

#include "kanjibar.h"
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QScrollBar>
#include <QSettings>

static QFont findKanjiBarFont(int pointSize) {
  static const QStringList preferred = {
      "Noto Sans CJK JP", "Noto Sans JP", "IPAGothic", "IPAPGothic",
      "Yu Gothic UI", "Meiryo", "MS Gothic"};
  QStringList available = QFontDatabase::families(QFontDatabase::Japanese);
  for (const QString &name : preferred) {
    if (available.contains(name)) {
      return QFont(name, pointSize);
    }
  }
  if (!available.isEmpty()) {
    return QFont(available.first(), pointSize);
  }
  QFont f;
  f.setPointSize(pointSize);
  return f;
}

KanjiBar::KanjiBar(QWidget *parent)
    : QToolBar(tr("Kanji Bar"), parent),
      m_converting(false),
      m_selectedIndex(0),
      m_modeLabel(nullptr),
      m_prevBtn(nullptr),
      m_nextBtn(nullptr),
      m_scrollArea(nullptr),
      m_stripWidget(nullptr),
      m_stripLayout(nullptr),
      m_countLabel(nullptr),
      m_commitBtn(nullptr),
      m_cancelBtn(nullptr),
      m_clearRecentBtn(nullptr) {
  setObjectName("KanjiBar");
  setAllowedAreas(Qt::TopToolBarArea | Qt::BottomToolBarArea);
  setMovable(true);
  setFloatable(false);

  setupUi();
  loadRecent();
  rebuildStrip();
}

KanjiBar::~KanjiBar() {
  saveRecent();
}

void KanjiBar::setupUi() {
  QWidget *container = new QWidget(this);
  QHBoxLayout *mainLayout = new QHBoxLayout(container);
  mainLayout->setContentsMargins(4, 2, 4, 2);
  mainLayout->setSpacing(4);

  QFont jpFont = findKanjiBarFont(12);

  // Mode / reading label
  m_modeLabel = new QLabel(tr("Recent:"), container);
  m_modeLabel->setFont(jpFont);
  m_modeLabel->setStyleSheet(
      "QLabel { color: #334; font-weight: bold; padding: 0 4px; }");
  mainLayout->addWidget(m_modeLabel);

  // Previous button
  m_prevBtn = new QToolButton(container);
  m_prevBtn->setText(QString::fromUtf8("◀"));
  m_prevBtn->setToolTip(tr("Previous candidate / scroll left"));
  m_prevBtn->setFocusPolicy(Qt::NoFocus);
  m_prevBtn->setAutoRaise(true);
  connect(m_prevBtn, &QToolButton::clicked, this, &KanjiBar::onPrevClicked);
  mainLayout->addWidget(m_prevBtn);

  // Scrollable strip of candidate / recent buttons
  m_scrollArea = new QScrollArea(container);
  m_scrollArea->setWidgetResizable(true);
  m_scrollArea->setFrameShape(QFrame::NoFrame);
  m_scrollArea->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scrollArea->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
  m_scrollArea->setFixedHeight(32);
  m_scrollArea->setFocusPolicy(Qt::NoFocus);

  m_stripWidget = new QWidget(m_scrollArea);
  m_stripLayout = new QHBoxLayout(m_stripWidget);
  m_stripLayout->setContentsMargins(0, 0, 0, 0);
  m_stripLayout->setSpacing(3);
  m_stripLayout->addStretch();

  m_scrollArea->setWidget(m_stripWidget);
  mainLayout->addWidget(m_scrollArea, 1);

  // Next button
  m_nextBtn = new QToolButton(container);
  m_nextBtn->setText(QString::fromUtf8("▶"));
  m_nextBtn->setToolTip(tr("Next candidate / scroll right"));
  m_nextBtn->setFocusPolicy(Qt::NoFocus);
  m_nextBtn->setAutoRaise(true);
  connect(m_nextBtn, &QToolButton::clicked, this, &KanjiBar::onNextClicked);
  mainLayout->addWidget(m_nextBtn);

  // Candidate counter (e.g. "1/12")
  m_countLabel = new QLabel(container);
  m_countLabel->setStyleSheet("QLabel { color: #556; padding: 0 4px; }");
  m_countLabel->setVisible(false);
  mainLayout->addWidget(m_countLabel);

  // Commit / Cancel buttons (shown only during active conversion)
  m_commitBtn = new QToolButton(container);
  m_commitBtn->setText(QString::fromUtf8("✓"));
  m_commitBtn->setToolTip(tr("Accept conversion (Enter)"));
  m_commitBtn->setFocusPolicy(Qt::NoFocus);
  m_commitBtn->setStyleSheet("QToolButton { color: #1a7f37; font-weight: bold; }");
  m_commitBtn->setVisible(false);
  connect(m_commitBtn, &QToolButton::clicked, this, &KanjiBar::commitRequested);
  mainLayout->addWidget(m_commitBtn);

  m_cancelBtn = new QToolButton(container);
  m_cancelBtn->setText(QString::fromUtf8("✕"));
  m_cancelBtn->setToolTip(tr("Cancel conversion (Esc)"));
  m_cancelBtn->setFocusPolicy(Qt::NoFocus);
  m_cancelBtn->setStyleSheet("QToolButton { color: #cf222e; font-weight: bold; }");
  m_cancelBtn->setVisible(false);
  connect(m_cancelBtn, &QToolButton::clicked, this, &KanjiBar::cancelRequested);
  mainLayout->addWidget(m_cancelBtn);

  // Clear recent button (shown only in idle mode when non-empty)
  m_clearRecentBtn = new QToolButton(container);
  m_clearRecentBtn->setText(tr("Clear"));
  m_clearRecentBtn->setToolTip(tr("Clear recent kanji history"));
  m_clearRecentBtn->setFocusPolicy(Qt::NoFocus);
  m_clearRecentBtn->setAutoRaise(true);
  connect(m_clearRecentBtn, &QToolButton::clicked,
          this, &KanjiBar::onClearRecentClicked);
  mainLayout->addWidget(m_clearRecentBtn);

  addWidget(container);
}

void KanjiBar::showCandidates(const QString &kana,
                              const QVector<DictionaryEntry> &candidates,
                              int selectedIndex) {
  m_converting = !candidates.isEmpty();
  m_currentKana = kana;
  m_candidates = candidates;
  m_selectedIndex = qBound(0, selectedIndex, qMax(0, candidates.size() - 1));

  rebuildStrip();
}

void KanjiBar::setSelectedIndex(int index) {
  if (!m_converting || m_candidates.isEmpty()) return;
  if (index < 0 || index >= m_candidates.size()) return;

  m_selectedIndex = index;
  updateHighlight();
  ensureSelectedVisible();
}

void KanjiBar::clearConversion() {
  if (!m_converting) return;
  m_converting = false;
  m_currentKana.clear();
  m_candidates.clear();
  m_selectedIndex = 0;

  rebuildStrip();
}

void KanjiBar::addRecentKanji(const QString &text) {
  QString trimmed = text.trimmed();
  if (trimmed.isEmpty()) return;

  // Only record entries containing at least one kanji/CJK character
  // (avoid polluting history with plain ASCII or short kana-only reverts)
  bool hasKanji = false;
  for (const QChar &ch : trimmed) {
    ushort u = ch.unicode();
    if ((u >= 0x4E00 && u <= 0x9FFF) ||
        (u >= 0x3400 && u <= 0x4DBF) ||
        (u >= 0xF900 && u <= 0xFAFF)) {
      hasKanji = true;
      break;
    }
  }
  if (!hasKanji) return;

  m_recentKanji.removeAll(trimmed);
  m_recentKanji.prepend(trimmed);
  while (m_recentKanji.size() > MAX_RECENT) {
    m_recentKanji.removeLast();
  }

  saveRecent();
  if (!m_converting) {
    rebuildStrip();
  }
}

void KanjiBar::loadRecent() {
  QSettings settings("JWPce", "JWPQt");
  m_recentKanji = settings.value("kanjiBar/recent").toStringList();
  while (m_recentKanji.size() > MAX_RECENT) {
    m_recentKanji.removeLast();
  }
}

void KanjiBar::saveRecent() const {
  QSettings settings("JWPce", "JWPQt");
  settings.setValue("kanjiBar/recent", m_recentKanji);
}

void KanjiBar::rebuildStrip() {
  // Remove and delete all existing widgets and spacers in the strip
  m_buttons.clear();
  while (QLayoutItem *item = m_stripLayout->takeAt(0)) {
    if (QWidget *w = item->widget()) {
      delete w;
    }
    delete item;
  }

  QFont jpFont = findKanjiBarFont(12);

  if (m_converting && !m_candidates.isEmpty()) {
    m_modeLabel->setText(QString::fromUtf8("【%1】").arg(m_currentKana));
    m_countLabel->setVisible(true);
    m_commitBtn->setVisible(true);
    m_cancelBtn->setVisible(true);
    m_clearRecentBtn->setVisible(false);

    for (int i = 0; i < m_candidates.size(); ++i) {
      const DictionaryEntry &entry = m_candidates[i];
      QString label = (i < 9)
          ? QString("%1:%2").arg(i + 1).arg(entry.kanji)
          : entry.kanji;

      QPushButton *btn = new QPushButton(label, m_stripWidget);
      btn->setFont(jpFont);
      btn->setFocusPolicy(Qt::NoFocus);
      btn->setFlat(true);
      btn->setMinimumHeight(26);
      btn->setToolTip(QString("%1 [%2] — %3")
                          .arg(entry.kanji, entry.reading, entry.meaning));

      connect(btn, &QPushButton::clicked, this, [this, i]() {
        emit candidateSelected(i);
      });

      m_stripLayout->addWidget(btn);
      m_buttons.append(btn);
    }

    m_stripLayout->addStretch();
    updateHighlight();
    ensureSelectedVisible();
  } else {
    m_modeLabel->setText(tr("Kanji:"));
    m_countLabel->setVisible(false);
    m_commitBtn->setVisible(false);
    m_cancelBtn->setVisible(false);
    m_clearRecentBtn->setVisible(!m_recentKanji.isEmpty());

    if (m_recentKanji.isEmpty()) {
      QLabel *emptyHint = new QLabel(
          tr("Type romaji + Space in Kanji mode to convert, or insert kanji to build quick history"),
          m_stripWidget);
      emptyHint->setStyleSheet("QLabel { color: #888; font-style: italic; }");
      m_stripLayout->addWidget(emptyHint);
    } else {
      for (const QString &text : m_recentKanji) {
        QPushButton *btn = new QPushButton(text, m_stripWidget);
        btn->setFont(jpFont);
        btn->setFocusPolicy(Qt::NoFocus);
        btn->setFlat(true);
        btn->setMinimumHeight(26);
        btn->setStyleSheet(
            "QPushButton { padding: 2px 6px; border: 1px solid #d0d7de; "
            "border-radius: 3px; background: #f6f8fa; }"
            "QPushButton:hover { background: #dbeafe; border-color: #60a5fa; }");
        btn->setToolTip(tr("Click to insert \"%1\"").arg(text));

        connect(btn, &QPushButton::clicked, this, [this, text]() {
          emit kanjiInsertRequested(text);
        });

        m_stripLayout->addWidget(btn);
        m_buttons.append(btn);
      }
    }

    m_stripLayout->addStretch();
  }
}

void KanjiBar::updateHighlight() {
  if (!m_converting) return;

  for (int i = 0; i < m_buttons.size(); ++i) {
    QPushButton *btn = m_buttons[i];
    if (i == m_selectedIndex) {
      btn->setStyleSheet(
          "QPushButton { padding: 2px 7px; border: 1px solid #1d4ed8; "
          "border-radius: 3px; background: #2563eb; color: white; font-weight: bold; }");
    } else {
      btn->setStyleSheet(
          "QPushButton { padding: 2px 7px; border: 1px solid #d0d7de; "
          "border-radius: 3px; background: #ffffff; color: #1f2328; }"
          "QPushButton:hover { background: #dbeafe; border-color: #60a5fa; }");
    }
  }

  m_countLabel->setText(
      QString("%1/%2").arg(m_selectedIndex + 1).arg(m_candidates.size()));
}

void KanjiBar::ensureSelectedVisible() {
  if (m_selectedIndex >= 0 && m_selectedIndex < m_buttons.size()) {
    m_scrollArea->ensureWidgetVisible(m_buttons[m_selectedIndex], 20, 0);
  }
}

void KanjiBar::onPrevClicked() {
  if (m_converting) {
    emit prevCandidateRequested();
  } else {
    QScrollBar *sb = m_scrollArea->horizontalScrollBar();
    sb->setValue(sb->value() - 120);
  }
}

void KanjiBar::onNextClicked() {
  if (m_converting) {
    emit nextCandidateRequested();
  } else {
    QScrollBar *sb = m_scrollArea->horizontalScrollBar();
    sb->setValue(sb->value() + 120);
  }
}

void KanjiBar::clearRecent() {
  onClearRecentClicked();
}

void KanjiBar::onClearRecentClicked() {
  m_recentKanji.clear();
  saveRecent();
  rebuildStrip();
}
