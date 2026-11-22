#include "jistable.h"
#include <QApplication>
#include <QGroupBox>
#include <QHeaderView>
#include <QHBoxLayout>
#include <QPushButton>
#include <QScrollArea>
#include <QVBoxLayout>

JISTable::JISTable(QWidget *parent) : QDialog(parent) {
  setWindowTitle(tr("JIS Character Table"));
  setMinimumSize(640, 500);
  setupUI();
  populateTable();
}

JISTable::~JISTable() {}

void JISTable::setupUI() {
  QVBoxLayout *mainLayout = new QVBoxLayout(this);

  // Search bar
  QHBoxLayout *searchLayout = new QHBoxLayout();
  searchLayout->addWidget(new QLabel(tr("Search:")));
  m_searchEdit = new QLineEdit(this);
  m_searchEdit->setPlaceholderText(tr("Type to jump to character (e.g. U+4E00 or 一)"));
  connect(m_searchEdit, &QLineEdit::textChanged,
          this, &JISTable::onSearchTextChanged);
  searchLayout->addWidget(m_searchEdit);
  mainLayout->addLayout(searchLayout);

  // Character table
  m_table = new QTableWidget(this);
  m_table->setColumnCount(COLS);
  m_table->setShowGrid(true);
  m_table->setSelectionMode(QAbstractItemView::SingleSelection);
  m_table->horizontalHeader()->setVisible(false);
  m_table->verticalHeader()->setVisible(false);
  m_table->setEditTriggers(QAbstractItemView::NoEditTriggers);

  // Fixed cell size for characters
  for (int c = 0; c < COLS; c++) {
    m_table->setColumnWidth(c, 36);
  }

  connect(m_table, &QTableWidget::cellClicked,
          this, &JISTable::onCellClicked);
  connect(m_table, &QTableWidget::cellDoubleClicked,
          this, &JISTable::onCellDoubleClicked);

  mainLayout->addWidget(m_table);

  // Info panel
  QHBoxLayout *infoLayout = new QHBoxLayout();
  m_charInfo = new QLabel(tr("—"), this);
  m_charInfo->setFont(QFont("serif", 24));
  m_charInfo->setMinimumWidth(40);
  m_charInfo->setAlignment(Qt::AlignCenter);
  infoLayout->addWidget(m_charInfo);

  QVBoxLayout *codeLayout = new QVBoxLayout();
  m_codeInfo = new QLabel(tr("No character selected"), this);
  codeLayout->addWidget(m_codeInfo);
  infoLayout->addLayout(codeLayout);
  infoLayout->addStretch();

  // Insert button
  QPushButton *insertBtn = new QPushButton(tr("Insert"), this);
  insertBtn->setToolTip(tr("Insert selected character into document"));
  connect(insertBtn, &QPushButton::clicked, this, &JISTable::insertSelectedChar);
  infoLayout->addWidget(insertBtn);

  QPushButton *closeBtn = new QPushButton(tr("Close"), this);
  connect(closeBtn, &QPushButton::clicked, this, &QDialog::accept);
  infoLayout->addWidget(closeBtn);

  mainLayout->addLayout(infoLayout);
}

/**
 * @brief Populate the table with character ranges
 */
void JISTable::populateTable() {
  m_table->setRowCount(0);

  // Section headers and ranges
  // Hiragana
  addSection(tr("── Hiragana ──"), 0x3041, 0x3096);
  // Katakana
  addSection(tr("── Katakana ──"), 0x30A1, 0x30F6);
  // Common Kanji (JIS Level 1 - Educational)
  addSection(tr("── CJK Unified Ideographs (Common) ──"), 0x4E00, 0x9FFF);

  // Resize rows
  for (int r = 0; r < m_table->rowCount(); r++) {
    m_table->setRowHeight(r, 36);
  }
}

void JISTable::addSection(const QString &title, uint32_t from, uint32_t to) {
  // Add section header row
  int headerRow = m_table->rowCount();
  m_table->insertRow(headerRow);
  QTableWidgetItem *header = new QTableWidgetItem(title);
  header->setBackground(QColor(220, 220, 240));
  header->setFlags(Qt::ItemIsEnabled); // not selectable
  QFont hf = header->font();
  hf.setBold(true);
  header->setFont(hf);
  m_table->setItem(headerRow, 0, header);
  m_table->setSpan(headerRow, 0, 1, COLS);

  // Fill characters
  int col = 0;
  int row = m_table->rowCount();
  m_table->insertRow(row);

  for (uint32_t cp = from; cp <= to; cp++) {
    // Skip non-printable or unassigned (simplified check)
    QChar ch(cp);
    if (ch.isNull()) continue;

    if (col == COLS) {
      col = 0;
      row = m_table->rowCount();
      m_table->insertRow(row);
    }

    QTableWidgetItem *item = new QTableWidgetItem(QString(ch));
    item->setTextAlignment(Qt::AlignCenter);
    item->setData(Qt::UserRole, QChar(cp));
    item->setToolTip(QString("U+%1").arg(cp, 4, 16, QChar('0')).toUpper());
    m_table->setItem(row, col, item);
    col++;
  }
}

void JISTable::onCellClicked(int row, int col) {
  QTableWidgetItem *item = m_table->item(row, col);
  if (!item) return;
  QChar ch = item->data(Qt::UserRole).toChar();
  if (ch.isNull()) return;

  m_charInfo->setText(QString(ch));
  m_codeInfo->setText(
      QString("U+%1").arg(static_cast<int>(ch.unicode()), 4, 16, QChar('0')).toUpper());
}

void JISTable::onCellDoubleClicked(int row, int col) {
  QTableWidgetItem *item = m_table->item(row, col);
  if (!item) return;
  QChar ch = item->data(Qt::UserRole).toChar();
  if (!ch.isNull()) {
    emit characterSelected(ch);
  }
}

void JISTable::insertSelectedChar() {
  QList<QTableWidgetItem *> selected = m_table->selectedItems();
  if (selected.isEmpty()) return;
  QChar ch = selected.first()->data(Qt::UserRole).toChar();
  if (!ch.isNull()) {
    emit characterSelected(ch);
  }
}

void JISTable::onSearchTextChanged(const QString &text) {
  if (text.isEmpty()) return;

  // Try parsing as a single character first
  if (text.length() == 1) {
    // Scroll to find that character
    for (int r = 0; r < m_table->rowCount(); r++) {
      for (int c = 0; c < m_table->columnCount(); c++) {
        QTableWidgetItem *item = m_table->item(r, c);
        if (item && item->data(Qt::UserRole).toChar() == text.at(0)) {
          m_table->scrollToItem(item);
          m_table->setCurrentItem(item);
          return;
        }
      }
    }
  }

  // Try to parse as U+XXXX hex code
  bool ok = false;
  uint cp = 0;
  QString trimmed = text.trimmed();
  if (trimmed.startsWith("U+", Qt::CaseInsensitive)) {
    cp = trimmed.mid(2).toUInt(&ok, 16);
  } else if (trimmed.length() == 4 || trimmed.length() == 5) {
    cp = trimmed.toUInt(&ok, 16);
  }

  if (ok && cp > 0) {
    QChar target(cp);
    for (int r = 0; r < m_table->rowCount(); r++) {
      for (int c = 0; c < m_table->columnCount(); c++) {
        QTableWidgetItem *item = m_table->item(r, c);
        if (item && item->data(Qt::UserRole).toChar() == target) {
          m_table->scrollToItem(item);
          m_table->setCurrentItem(item);
          return;
        }
      }
    }
  }
}
