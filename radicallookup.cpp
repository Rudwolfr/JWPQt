//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Radical Lookup Dialog                          //
//                                                                   //
//  Ported and expanded from jwp_radl.cpp by Glenn Rosenthal.       //
//                                                                   //
//===================================================================//

#include "radicallookup.h"
#include <algorithm>
#include <QApplication>
#include <QFont>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QMessageBox>
#include <QSplitter>
#include <QVBoxLayout>

//-------------------------------------------------------------------
//  Stroke counts for the 214 Kangxi radicals (index 1–214)
//  Standard Nelson radical ordering.
//-------------------------------------------------------------------
static const int KANGXI_STROKES[215] = {
  0,  // index 0 unused
  1,1,1,1,1,1,                                   // 1–6     (1 stroke)
  2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2, // 7–29   (2 strokes)
  3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3,3, // 30–52  (3 strokes)
  3,3,3,3,3,3,3,3,                                 // 53–60  (3 strokes)
  4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4,4, // 61–83  (4 strokes)
  4,4,4,4,4,4,4,4,4,4,                             // 84–94  (4 strokes, 86=fire etc.)
  5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5,5, // 95–117 (5 strokes)
  6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6,6, // 118–140 (6 strokes)
  6,6,6,6,6,6,6,6,6,                               // 141–149 (6 strokes)
  7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7,7, // 150–172 (7 strokes)
  7,7,7,7,                                          // 173–176 (7 strokes)
  8,8,8,8,8,8,8,8,8,8,8,8,8,                       // 177–189 (8 strokes)
  9,9,9,9,9,9,9,                                    // 190–196 (9 strokes)
  10,10,10,10,                                       // 197–200 (10 strokes)
  11,11,11,11,                                       // 201–204 (11 strokes)
  12,12,                                              // 205–206 (12 strokes)
  13,13,                                              // 207–208 (13 strokes)
  14,                                                 // 209     (14 strokes)
  15,                                                 // 210     (15 strokes)
  16,                                                 // 211     (16 strokes)
  17                                                  // 212     (17 strokes)
};
// Note: indices 213-214 would be needed but Kangxi only has 214 radicals.
// We'll handle the remaining in buildRadicalTable if the array is short.

//===================================================================
//  Constructor / Destructor
//===================================================================

RadicalLookup::RadicalLookup(KanjiInfoData *infoData, QWidget *parent)
    : QDialog(parent), m_infoData(infoData) {
  setWindowTitle(tr("Radical Lookup"));
  setMinimumSize(700, 550);
  resize(800, 600);

  m_radicalToKanji.resize(215);  // 0–214
  m_radicalStrokes.resize(215, 0);

  // Copy static stroke data
  for (int i = 1; i <= 212; i++) {
    m_radicalStrokes[i] = KANGXI_STROKES[i];
  }
  // Fill remaining radicals (213–214) if the static table is short
  if (m_radicalStrokes.size() > 213) m_radicalStrokes[213] = 17;
  if (m_radicalStrokes.size() > 214) m_radicalStrokes[214] = 17;

  setupUI();
  buildRadicalTable();
  buildKanjiIndex();
}

RadicalLookup::~RadicalLookup() {}

//-------------------------------------------------------------------
//  Build an index from each radical number to the kanji that use it
//-------------------------------------------------------------------
void RadicalLookup::buildKanjiIndex() {
  if (!m_infoData || !m_infoData->isLoaded()) return;

  // Scan every JIS kanji (rows 0x30–0x74, cells 0x21–0x7E)
  // by iterating the Unicode→JIS map we can reach via getInfo()
  // We iterate CJK Unified Ideographs range: U+4E00 – U+9FFF

  for (ushort u = 0x4E00; u <= 0x9FFF; u++) {
    QChar ch(u);
    KanjiInfoRecord rec = m_infoData->getInfo(ch, INFO_FIXED);
    if (!rec.valid) continue;
    if (rec.bushu >= 1 && rec.bushu <= 214) {
      m_radicalToKanji[rec.bushu].append(u);
    }
    // Also index by classical radical if different
    if (rec.classical > 0 && rec.classical != rec.bushu &&
        rec.classical <= 214) {
      m_radicalToKanji[rec.classical].append(u);
    }
  }

  // Sort each radical's kanji list by stroke count for consistent display
  for (int r = 1; r <= 214; r++) {
    std::sort(m_radicalToKanji[r].begin(), m_radicalToKanji[r].end(),
              [this](ushort a, ushort b) {
      int sa = m_infoData->getStrokeCount(QChar(a));
      int sb = m_infoData->getStrokeCount(QChar(b));
      if (sa != sb) return sa < sb;
      return a < b;
    });
  }
}

//-------------------------------------------------------------------
//  Setup the dialog UI
//-------------------------------------------------------------------
void RadicalLookup::setupUI() {
  QVBoxLayout *mainLayout = new QVBoxLayout(this);

  QSplitter *splitter = new QSplitter(Qt::Vertical, this);

  // ===== Top: Radical selection =====
  QWidget *topWidget = new QWidget(splitter);
  QVBoxLayout *topLayout = new QVBoxLayout(topWidget);
  topLayout->setContentsMargins(0, 0, 0, 0);

  QLabel *radTitle = new QLabel(tr("Select radicals (click to toggle):"), topWidget);
  radTitle->setStyleSheet("font-weight: bold;");
  topLayout->addWidget(radTitle);

  m_radicalTable = new QTableWidget(topWidget);
  m_radicalTable->setColumnCount(RAD_COLS);
  m_radicalTable->setShowGrid(true);
  m_radicalTable->setSelectionMode(QAbstractItemView::NoSelection);
  m_radicalTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_radicalTable->horizontalHeader()->setVisible(false);
  m_radicalTable->verticalHeader()->setVisible(false);
  m_radicalTable->setStyleSheet(
      "QTableWidget::item { padding: 2px; }"
      "QTableWidget::item:hover { background: #D0E0F0; }");

  QFont radFont("Noto Sans CJK JP", 14);
  radFont.setStyleHint(QFont::System);
  m_radicalTable->setFont(radFont);

  for (int c = 0; c < RAD_COLS; c++) {
    m_radicalTable->setColumnWidth(c, 48);
  }

  connect(m_radicalTable, &QTableWidget::cellClicked,
          this, &RadicalLookup::onRadicalClicked);
  topLayout->addWidget(m_radicalTable);

  // Controls row
  QHBoxLayout *ctrlLayout = new QHBoxLayout();

  m_clearBtn = new QPushButton(tr("Clear Selection"), topWidget);
  connect(m_clearBtn, &QPushButton::clicked,
          this, &RadicalLookup::onClearClicked);
  ctrlLayout->addWidget(m_clearBtn);

  ctrlLayout->addSpacing(16);
  ctrlLayout->addWidget(new QLabel(tr("Filter by total strokes:"), topWidget));

  m_strokeFilter = new QSpinBox(topWidget);
  m_strokeFilter->setRange(0, 30);
  m_strokeFilter->setSpecialValueText(tr("Any"));
  m_strokeFilter->setValue(0);
  connect(m_strokeFilter, QOverload<int>::of(&QSpinBox::valueChanged),
          this, &RadicalLookup::onStrokeFilterChanged);
  ctrlLayout->addWidget(m_strokeFilter);

  ctrlLayout->addStretch();

  m_statusLabel = new QLabel(tr("Select a radical to begin"), topWidget);
  ctrlLayout->addWidget(m_statusLabel);
  topLayout->addLayout(ctrlLayout);

  splitter->addWidget(topWidget);

  // ===== Bottom: Results grid =====
  QWidget *bottomWidget = new QWidget(splitter);
  QVBoxLayout *bottomLayout = new QVBoxLayout(bottomWidget);
  bottomLayout->setContentsMargins(0, 0, 0, 0);

  QLabel *resTitle = new QLabel(tr("Matching kanji (double-click to insert):"), bottomWidget);
  resTitle->setStyleSheet("font-weight: bold;");
  bottomLayout->addWidget(resTitle);

  m_resultTable = new QTableWidget(bottomWidget);
  m_resultTable->setColumnCount(RES_COLS);
  m_resultTable->setShowGrid(true);
  m_resultTable->setSelectionMode(QAbstractItemView::SingleSelection);
  m_resultTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_resultTable->horizontalHeader()->setVisible(false);
  m_resultTable->verticalHeader()->setVisible(false);

  QFont resFont("Noto Sans CJK JP", 16);
  resFont.setStyleHint(QFont::System);
  m_resultTable->setFont(resFont);

  for (int c = 0; c < RES_COLS; c++) {
    m_resultTable->setColumnWidth(c, 40);
  }

  connect(m_resultTable, &QTableWidget::cellDoubleClicked,
          this, &RadicalLookup::onResultDoubleClicked);
  connect(m_resultTable, &QTableWidget::cellClicked,
          this, &RadicalLookup::onResultClicked);
  bottomLayout->addWidget(m_resultTable);

  // Kanji preview row
  QHBoxLayout *previewLayout = new QHBoxLayout();

  m_kanjiPreview = new QLabel(QString::fromUtf8("—"), bottomWidget);
  QFont previewFont("Noto Sans CJK JP", 36);
  previewFont.setStyleHint(QFont::System);
  m_kanjiPreview->setFont(previewFont);
  m_kanjiPreview->setAlignment(Qt::AlignCenter);
  m_kanjiPreview->setMinimumWidth(60);
  m_kanjiPreview->setFrameStyle(QLabel::StyledPanel | QLabel::Sunken);
  previewLayout->addWidget(m_kanjiPreview);

  m_kanjiInfoLabel = new QLabel(bottomWidget);
  m_kanjiInfoLabel->setWordWrap(true);
  previewLayout->addWidget(m_kanjiInfoLabel, 1);

  m_insertBtn = new QPushButton(tr("Insert"), bottomWidget);
  m_insertBtn->setEnabled(false);
  connect(m_insertBtn, &QPushButton::clicked, this, [this]() {
    QString text = m_kanjiPreview->text();
    if (!text.isEmpty() && text != QString::fromUtf8("—") &&
        text.length() == 1) {
      emit kanjiSelected(text.at(0));
    }
  });
  previewLayout->addWidget(m_insertBtn);

  QPushButton *closeBtn = new QPushButton(tr("Close"), bottomWidget);
  connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
  previewLayout->addWidget(closeBtn);

  bottomLayout->addLayout(previewLayout);
  splitter->addWidget(bottomWidget);

  // Set initial splitter proportions (60% radicals, 40% results)
  splitter->setStretchFactor(0, 3);
  splitter->setStretchFactor(1, 2);

  mainLayout->addWidget(splitter);
}

//-------------------------------------------------------------------
//  Build the radical grid organized by stroke count
//-------------------------------------------------------------------
void RadicalLookup::buildRadicalTable() {
  m_radicalTable->setRowCount(0);

  int currentStrokes = 0;
  int col = 0;
  int row = -1;

  for (int rad = 1; rad <= 214; rad++) {
    int strokes = m_radicalStrokes[rad];
    if (strokes == 0) strokes = 1;  // Fallback

    // Start new stroke-count section
    if (strokes != currentStrokes) {
      currentStrokes = strokes;

      // Add header row
      row = m_radicalTable->rowCount();
      m_radicalTable->insertRow(row);
      m_radicalTable->setRowHeight(row, 24);

      QTableWidgetItem *header = new QTableWidgetItem(
          tr("%1 stroke%2").arg(strokes).arg(strokes > 1 ? "s" : ""));
      header->setBackground(QColor(220, 220, 240));
      header->setForeground(QColor(60, 60, 100));
      QFont hf = header->font();
      hf.setBold(true);
      hf.setPointSize(9);
      header->setFont(hf);
      header->setFlags(Qt::ItemIsEnabled);
      m_radicalTable->setItem(row, 0, header);
      m_radicalTable->setSpan(row, 0, 1, RAD_COLS);

      // Start a new data row
      col = 0;
      row = m_radicalTable->rowCount();
      m_radicalTable->insertRow(row);
      m_radicalTable->setRowHeight(row, 40);
    }

    if (col == RAD_COLS) {
      col = 0;
      row = m_radicalTable->rowCount();
      m_radicalTable->insertRow(row);
      m_radicalTable->setRowHeight(row, 40);
    }

    QChar radChar = KanjiInfoData::bushuSymbol(rad);
    QTableWidgetItem *item = new QTableWidgetItem(QString(radChar));
    item->setTextAlignment(Qt::AlignCenter);
    item->setData(Qt::UserRole, rad);  // Store radical number
    item->setToolTip(tr("Radical %1 (%2 strokes)")
                         .arg(rad)
                         .arg(m_radicalStrokes[rad]));
    m_radicalTable->setItem(row, col, item);
    col++;
  }
}

//-------------------------------------------------------------------
//  Radical clicked: toggle selection and update results
//-------------------------------------------------------------------
void RadicalLookup::onRadicalClicked(int row, int col) {
  QTableWidgetItem *item = m_radicalTable->item(row, col);
  if (!item) return;

  QVariant radVar = item->data(Qt::UserRole);
  if (!radVar.isValid()) return;  // Header row

  int rad = radVar.toInt();
  if (rad < 1 || rad > 214) return;

  // Toggle selection
  if (m_selectedRadicals.contains(rad)) {
    m_selectedRadicals.remove(rad);
  } else {
    m_selectedRadicals.insert(rad);
  }

  highlightSelectedRadicals();
  updateResults();
}

//-------------------------------------------------------------------
//  Visual highlight of selected radicals
//-------------------------------------------------------------------
void RadicalLookup::highlightSelectedRadicals() {
  for (int r = 0; r < m_radicalTable->rowCount(); r++) {
    for (int c = 0; c < m_radicalTable->columnCount(); c++) {
      QTableWidgetItem *item = m_radicalTable->item(r, c);
      if (!item) continue;

      QVariant radVar = item->data(Qt::UserRole);
      if (!radVar.isValid()) continue;

      int rad = radVar.toInt();
      if (m_selectedRadicals.contains(rad)) {
        item->setBackground(QColor(100, 160, 255));
        item->setForeground(Qt::white);
        QFont f = item->font();
        f.setBold(true);
        item->setFont(f);
      } else {
        item->setBackground(Qt::white);
        item->setForeground(Qt::black);
        QFont f = item->font();
        f.setBold(false);
        item->setFont(f);
      }
    }
  }
}

//-------------------------------------------------------------------
//  Clear all selected radicals
//-------------------------------------------------------------------
void RadicalLookup::onClearClicked() {
  m_selectedRadicals.clear();
  highlightSelectedRadicals();
  m_resultTable->setRowCount(0);
  m_kanjiPreview->setText(QString::fromUtf8("—"));
  m_kanjiInfoLabel->clear();
  m_insertBtn->setEnabled(false);
  m_statusLabel->setText(tr("Select a radical to begin"));
  m_strokeFilter->setValue(0);
}

//-------------------------------------------------------------------
//  Stroke filter spinner changed
//-------------------------------------------------------------------
void RadicalLookup::onStrokeFilterChanged(int /*value*/) {
  if (!m_selectedRadicals.isEmpty()) {
    updateResults();
  }
}

//-------------------------------------------------------------------
//  Recompute results based on selected radicals
//-------------------------------------------------------------------
void RadicalLookup::updateResults() {
  m_resultTable->setRowCount(0);
  m_kanjiPreview->setText(QString::fromUtf8("—"));
  m_kanjiInfoLabel->clear();
  m_insertBtn->setEnabled(false);

  if (m_selectedRadicals.isEmpty()) {
    m_statusLabel->setText(tr("Select a radical to begin"));
    return;
  }

  // Find kanji that appear in ALL selected radicals (intersection)
  QSet<ushort> candidates;
  bool first = true;

  for (int rad : m_selectedRadicals) {
    QSet<ushort> radSet(m_radicalToKanji[rad].begin(),
                        m_radicalToKanji[rad].end());
    if (first) {
      candidates = radSet;
      first = false;
    } else {
      candidates.intersect(radSet);
    }
  }

  // Apply stroke filter
  int strokeFilter = m_strokeFilter->value();
  QVector<ushort> filtered;
  for (ushort u : candidates) {
    if (strokeFilter > 0) {
      int sc = m_infoData->getStrokeCount(QChar(u));
      if (sc != strokeFilter) continue;
    }
    filtered.append(u);
  }

  // Sort by stroke count then code point
  std::sort(filtered.begin(), filtered.end(),
            [this](ushort a, ushort b) {
    int sa = m_infoData->getStrokeCount(QChar(a));
    int sb = m_infoData->getStrokeCount(QChar(b));
    if (sa != sb) return sa < sb;
    return a < b;
  });

  // Populate results grid
  int col = 0;
  int row = 0;
  if (!filtered.isEmpty()) {
    m_resultTable->insertRow(0);
    m_resultTable->setRowHeight(0, 36);
  }

  for (ushort u : filtered) {
    if (col == RES_COLS) {
      col = 0;
      row = m_resultTable->rowCount();
      m_resultTable->insertRow(row);
      m_resultTable->setRowHeight(row, 36);
    }

    QChar ch(u);
    QTableWidgetItem *item = new QTableWidgetItem(QString(ch));
    item->setTextAlignment(Qt::AlignCenter);
    item->setData(Qt::UserRole, QChar(u));

    int sc = m_infoData->getStrokeCount(ch);
    item->setToolTip(tr("U+%1  %2 strokes")
                         .arg(u, 4, 16, QChar('0')).toUpper()
                         .arg(sc));
    m_resultTable->setItem(row, col, item);
    col++;
  }

  // Status
  m_statusLabel->setText(
      tr("%1 kanji found").arg(filtered.size()));
}

//-------------------------------------------------------------------
//  Result clicked: show preview
//-------------------------------------------------------------------
void RadicalLookup::onResultClicked(int row, int col) {
  QTableWidgetItem *item = m_resultTable->item(row, col);
  if (!item) return;

  QChar ch = item->data(Qt::UserRole).toChar();
  if (ch.isNull()) return;

  m_kanjiPreview->setText(QString(ch));
  m_insertBtn->setEnabled(true);

  // Show brief info
  if (m_infoData && m_infoData->isLoaded()) {
    KanjiInfoRecord rec = m_infoData->getInfo(ch, INFO_FIXED | INFO_STRINGS);
    if (rec.valid) {
      QStringList info;
      if (rec.strokes)
        info << tr("Strokes: %1").arg(rec.strokes);
      if (rec.bushu) {
        QChar radGlyph = KanjiInfoData::bushuSymbol(rec.bushu);
        info << tr("Radical: %1 %2").arg(radGlyph).arg(rec.bushu);
      }
      if (rec.grade)
        info << tr("Grade: %1").arg(rec.grade);
      if (!rec.meanings.isEmpty())
        info << rec.meanings.join("; ");
      if (!rec.on_yomi.isEmpty())
        info << tr("On: %1").arg(rec.on_yomi.join(", "));
      if (!rec.kun_yomi.isEmpty())
        info << tr("Kun: %1").arg(rec.kun_yomi.join(", "));

      m_kanjiInfoLabel->setText(info.join("  |  "));
    } else {
      m_kanjiInfoLabel->setText(
          tr("U+%1").arg(static_cast<uint>(ch.unicode()), 4, 16, QChar('0')).toUpper());
    }
  }
}

//-------------------------------------------------------------------
//  Result double-clicked: emit kanji for insertion
//-------------------------------------------------------------------
void RadicalLookup::onResultDoubleClicked(int row, int col) {
  QTableWidgetItem *item = m_resultTable->item(row, col);
  if (!item) return;

  QChar ch = item->data(Qt::UserRole).toChar();
  if (!ch.isNull()) {
    emit kanjiSelected(ch);
  }
}
