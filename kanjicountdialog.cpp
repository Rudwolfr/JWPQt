//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Count Dialog                             //
//                                                                   //
//  Counts unique kanji in the document, sorted by frequency.        //
//  Ported from do_kanjicount() in jwp_info.cpp.                     //
//                                                                   //
//===================================================================//

#include "kanjicountdialog.h"
#include "kanjinfodata.h"

#include <algorithm>
#include <QCheckBox>
#include <QDialogButtonBox>
#include <QFont>
#include <QGridLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QListWidget>
#include <QPushButton>
#include <QVBoxLayout>

#include <algorithm>

//-------------------------------------------------------------------
//  Constructor
//-------------------------------------------------------------------
KanjiCountDialog::KanjiCountDialog(const QString &documentText,
                                   KanjiInfoData *infoData,
                                   QWidget *parent)
    : QDialog(parent),
      m_documentText(documentText),
      m_infoData(infoData) {
  setWindowTitle(tr("Kanji Count"));
  setMinimumSize(550, 500);
  setupUI();
  performCount();
}

//-------------------------------------------------------------------
//  Build the dialog UI
//-------------------------------------------------------------------
void KanjiCountDialog::setupUI() {
  auto *mainLayout = new QVBoxLayout(this);

  // --- Options group ---
  auto *optGroup = new QGroupBox(tr("Display Options"));
  auto *optLayout = new QHBoxLayout(optGroup);

  m_chkFrequency = new QCheckBox(tr("Frequency"));
  m_chkOnYomi    = new QCheckBox(tr("On-yomi"));
  m_chkKunYomi   = new QCheckBox(tr("Kun-yomi"));
  m_chkMeanings  = new QCheckBox(tr("Meanings"));

  m_chkFrequency->setChecked(true);
  m_chkOnYomi->setChecked(true);
  m_chkKunYomi->setChecked(false);
  m_chkMeanings->setChecked(true);

  optLayout->addWidget(m_chkFrequency);
  optLayout->addWidget(m_chkOnYomi);
  optLayout->addWidget(m_chkKunYomi);
  optLayout->addWidget(m_chkMeanings);

  connect(m_chkFrequency, &QCheckBox::toggled, this, &KanjiCountDialog::buildResults);
  connect(m_chkOnYomi,    &QCheckBox::toggled, this, &KanjiCountDialog::buildResults);
  connect(m_chkKunYomi,   &QCheckBox::toggled, this, &KanjiCountDialog::buildResults);
  connect(m_chkMeanings,  &QCheckBox::toggled, this, &KanjiCountDialog::buildResults);

  mainLayout->addWidget(optGroup);

  // --- Results list ---
  m_listWidget = new QListWidget;
  m_listWidget->setFont(QFont("Noto Sans CJK JP", 11));
  m_listWidget->setAlternatingRowColors(true);
  connect(m_listWidget, &QListWidget::itemDoubleClicked,
          this, &KanjiCountDialog::onItemDoubleClicked);
  mainLayout->addWidget(m_listWidget, 1);

  // --- Statistics group ---
  auto *statsGroup = new QGroupBox(tr("Statistics"));
  auto *statsGrid  = new QGridLayout(statsGroup);

  auto addStatRow = [&](int row, const QString &label, QLabel *&valueLabel) {
    statsGrid->addWidget(new QLabel(label), row, 0);
    valueLabel = new QLabel("0");
    valueLabel->setAlignment(Qt::AlignRight);
    statsGrid->addWidget(valueLabel, row, 1);
  };

  addStatRow(0, tr("Total characters:"),   m_lblTotal);
  addStatRow(1, tr("Kanji:"),              m_lblKanji);
  addStatRow(2, tr("Unique kanji:"),       m_lblUniqueKanji);
  addStatRow(3, tr("Hiragana:"),           m_lblHiragana);
  addStatRow(4, tr("Katakana:"),           m_lblKatakana);
  addStatRow(5, tr("ASCII:"),              m_lblAscii);
  addStatRow(6, tr("Full-width:"),         m_lblFullwidth);
  addStatRow(7, tr("Other:"),              m_lblOther);

  statsGrid->setColumnStretch(0, 1);
  statsGrid->setColumnStretch(1, 0);

  mainLayout->addWidget(statsGroup);

  // --- Button box ---
  auto *buttons = new QDialogButtonBox(QDialogButtonBox::Close);
  connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
  mainLayout->addWidget(buttons);
}

//-------------------------------------------------------------------
//  Classify a single character
//-------------------------------------------------------------------
void KanjiCountDialog::classifyCharacter(QChar ch) {
  m_stats.total++;
  ushort u = ch.unicode();

  // Hiragana: U+3040–U+309F
  if (u >= 0x3040 && u <= 0x309F) {
    m_stats.hiragana++;
    return;
  }

  // Katakana: U+30A0–U+30FF (includes long vowel mark ー)
  if (u >= 0x30A0 && u <= 0x30FF) {
    m_stats.katakana++;
    return;
  }

  // Half-width katakana: U+FF65–U+FF9F
  if (u >= 0xFF65 && u <= 0xFF9F) {
    m_stats.katakana++;
    return;
  }

  // ASCII: U+0020–U+007E
  if (u >= 0x0020 && u <= 0x007E) {
    m_stats.ascii++;
    return;
  }

  // Full-width ASCII (JASCII): U+FF01–U+FF5E
  if (u >= 0xFF01 && u <= 0xFF5E) {
    m_stats.fullwidth++;
    return;
  }

  // Full-width space
  if (u == 0x3000) {
    m_stats.fullwidth++;
    return;
  }

  // CJK Unified Ideographs (kanji)
  if ((u >= 0x4E00 && u <= 0x9FFF) ||   // CJK Unified
      (u >= 0x3400 && u <= 0x4DBF) ||   // Extension A
      (u >= 0xF900 && u <= 0xFAFF)) {   // CJK Compatibility
    m_stats.kanji++;
    m_kanjiCounts[u]++;
    return;
  }

  // Everything else
  if (!ch.isNull() && u != '\n' && u != '\r') {
    m_stats.other++;
  }
}

//-------------------------------------------------------------------
//  Count all characters in the document
//-------------------------------------------------------------------
void KanjiCountDialog::performCount() {
  // Reset
  m_stats = CharStats();
  m_kanjiCounts.clear();
  m_entries.clear();

  // Classify each character
  for (const QChar &ch : m_documentText) {
    classifyCharacter(ch);
  }

  m_stats.uniqueKanji = m_kanjiCounts.size();

  // Build sorted entry list
  m_entries.reserve(m_kanjiCounts.size());
  for (auto it = m_kanjiCounts.constBegin(); it != m_kanjiCounts.constEnd(); ++it) {
    KanjiCountEntry entry;
    entry.kanji = QChar(it.key());
    entry.count = it.value();

    // Look up readings/meanings from kanjinfo.dat if available
    if (m_infoData && m_infoData->isLoaded()) {
      KanjiInfoRecord rec = m_infoData->getInfo(entry.kanji, INFO_STRINGS);
      if (rec.valid) {
        entry.on_yomi  = rec.on_yomi.join(QChar(0x30FB));   // ・
        entry.kun_yomi = rec.kun_yomi.join(QChar(0x30FB));
        entry.meanings = rec.meanings.join(", ");
      }
    }

    m_entries.append(entry);
  }

  // Sort by frequency (descending), then by Unicode code point
  std::sort(m_entries.begin(), m_entries.end(),
            [](const KanjiCountEntry &a, const KanjiCountEntry &b) {
    if (a.count != b.count) return a.count > b.count;
    return a.kanji < b.kanji;
  });

  // Update stats labels
  m_lblTotal->setText(QString::number(m_stats.total));
  m_lblKanji->setText(QString::number(m_stats.kanji));
  m_lblUniqueKanji->setText(QString::number(m_stats.uniqueKanji));
  m_lblHiragana->setText(QString::number(m_stats.hiragana));
  m_lblKatakana->setText(QString::number(m_stats.katakana));
  m_lblAscii->setText(QString::number(m_stats.ascii));
  m_lblFullwidth->setText(QString::number(m_stats.fullwidth));
  m_lblOther->setText(QString::number(m_stats.other));

  // Populate list
  buildResults();
}

//-------------------------------------------------------------------
//  Build the display list from current entries and display options
//-------------------------------------------------------------------
void KanjiCountDialog::buildResults() {
  m_listWidget->clear();

  bool showFreq    = m_chkFrequency->isChecked();
  bool showOn      = m_chkOnYomi->isChecked();
  bool showKun     = m_chkKunYomi->isChecked();
  bool showMeaning = m_chkMeanings->isChecked();

  for (const KanjiCountEntry &e : m_entries) {
    QString line = e.kanji;

    if (showFreq) {
      line += QString("  ×%1").arg(e.count);
    }

    if (showOn && !e.on_yomi.isEmpty()) {
      line += QString("  [%1]").arg(e.on_yomi);
    }

    if (showKun && !e.kun_yomi.isEmpty()) {
      line += QString("  {%1}").arg(e.kun_yomi);
    }

    if (showMeaning && !e.meanings.isEmpty()) {
      line += QString("  — %1").arg(e.meanings);
    }

    m_listWidget->addItem(line);
  }
}

//-------------------------------------------------------------------
//  Double-click on a list item — could be used to show Kanji Info
//-------------------------------------------------------------------
void KanjiCountDialog::onItemDoubleClicked() {
  int row = m_listWidget->currentRow();
  if (row >= 0 && row < m_entries.size()) {
    // Future: could emit a signal to show this kanji in the info panel
    // For now, just a no-op placeholder
  }
}
