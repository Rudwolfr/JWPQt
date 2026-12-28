#include "dictionarylookup.h"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QFont>
#include <QFontDatabase>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSettings>
#include <QVBoxLayout>

/**
 * @brief Find the best available Japanese font on this system
 *
 * Searches QFontDatabase for known CJK-capable fonts in preference
 * order and returns the first one found.  Falls back to the default
 * system font if none are available.
 */
static QFont findJapaneseFont(int pointSize) {
  static const QStringList preferred = {
      "Noto Sans CJK JP", "Noto Sans JP", "IPAGothic", "IPAPGothic",
      "IPAMincho", "TakaoGothic", "VL Gothic", "Droid Sans Japanese",
      "WenQuanYi Micro Hei"};

  QStringList available = QFontDatabase::families(QFontDatabase::Japanese);

  // Try preferred fonts first
  for (const QString &name : preferred) {
    if (available.contains(name)) {
      QFont f(name, pointSize);
      return f;
    }
  }

  // Fall back to any font that claims Japanese support
  if (!available.isEmpty()) {
    QFont f(available.first(), pointSize);
    return f;
  }

  // Last resort: system default at requested size
  QFont f;
  f.setPointSize(pointSize);
  return f;
}

/**
 * @brief Construct the dictionary lookup panel
 *
 * Creates a dockable panel containing:
 *  - A search field with a "Search" button, search mode combo, and "Names"
 *    checkbox
 *  - A scrollable results list
 *  - A status label showing match count
 *
 * Double-clicking an entry emits insertRequested() with the kanji text.
 */
DictionaryLookup::DictionaryLookup(QWidget *parent)
    : QDockWidget(tr("Dictionary Lookup"), parent),
      m_searchField(nullptr), m_searchBtn(nullptr),
      m_searchModeCombo(nullptr), m_namesCheckBox(nullptr),
      m_resultsList(nullptr), m_statusLabel(nullptr),
      m_dict(nullptr), m_nameDict(nullptr), m_maxResults(200) {
  setupUi();
  applySettings();
}

void DictionaryLookup::setupUi() {
  // Container widget for the dock
  QWidget *container = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(container);
  layout->setContentsMargins(4, 4, 4, 4);
  layout->setSpacing(4);

  // --- Search row ---
  QHBoxLayout *searchRow = new QHBoxLayout();
  searchRow->setSpacing(4);

  // Use the best available Japanese-capable font
  QFont jpFont = findJapaneseFont(14);

  m_searchField = new QLineEdit(container);
  m_searchField->setPlaceholderText(tr("Enter Japanese or English..."));
  m_searchField->setClearButtonEnabled(true);
  m_searchField->setFont(jpFont);
  m_searchField->setMinimumHeight(30);
  searchRow->addWidget(m_searchField);

  m_searchBtn = new QPushButton(tr("Search"), container);
  m_searchBtn->setMinimumHeight(30);
  searchRow->addWidget(m_searchBtn);

  layout->addLayout(searchRow);

  // --- Options row ---
  QHBoxLayout *optionsRow = new QHBoxLayout();
  optionsRow->setSpacing(8);

  QLabel *modeLabel = new QLabel(tr("Match:"), container);
  optionsRow->addWidget(modeLabel);

  m_searchModeCombo = new QComboBox(container);
  m_searchModeCombo->addItem(tr("Contains"),    SEARCH_CONTAINS);
  m_searchModeCombo->addItem(tr("Begins with"), SEARCH_BEGINS_WITH);
  m_searchModeCombo->addItem(tr("Ends with"),   SEARCH_ENDS_WITH);
  m_searchModeCombo->addItem(tr("Exact match"), SEARCH_EXACT);
  m_searchModeCombo->setToolTip(tr("How to match the search term against "
                                    "dictionary entries"));
  optionsRow->addWidget(m_searchModeCombo);

  optionsRow->addStretch();

  m_namesCheckBox = new QCheckBox(tr("Names"), container);
  m_namesCheckBox->setToolTip(tr("Include ENAMDICT name search results"));
  optionsRow->addWidget(m_namesCheckBox);

  layout->addLayout(optionsRow);

  // --- Results list ---
  m_resultsList = new QListWidget(container);
  m_resultsList->setAlternatingRowColors(true);
  m_resultsList->setFont(jpFont);
  // Give each row enough height for kanji to render clearly
  m_resultsList->setSpacing(2);
  layout->addWidget(m_resultsList, 1); // stretch factor 1

  // --- Status label ---
  m_statusLabel = new QLabel(tr("Ready"), container);
  m_statusLabel->setStyleSheet("color: gray; font-size: 11px;");
  layout->addWidget(m_statusLabel);

  container->setLayout(layout);
  setWidget(container);

  // Connections
  connect(m_searchBtn, &QPushButton::clicked,
          this, &DictionaryLookup::performSearch);
  connect(m_searchField, &QLineEdit::returnPressed,
          this, &DictionaryLookup::performSearch);
  connect(m_resultsList, &QListWidget::itemDoubleClicked,
          this, &DictionaryLookup::onItemDoubleClicked);
}

void DictionaryLookup::applySettings() {
  QSettings settings("JWPce", "JWPQt");
  int mode = settings.value("dict/defaultSearchMode", SEARCH_CONTAINS).toInt();
  if (m_searchModeCombo) {
    int idx = m_searchModeCombo->findData(mode);
    if (idx >= 0) m_searchModeCombo->setCurrentIndex(idx);
  }
  if (m_namesCheckBox) {
    bool namesDefault = settings.value("dict/searchNamesDefault", false).toBool();
    m_namesCheckBox->setChecked(namesDefault);
  }
  m_maxResults = qBound(20, settings.value("dict/maxResults", 200).toInt(), 2000);
}

void DictionaryLookup::setDictionary(EdictDictionary *dict) {
  m_dict = dict;
}

void DictionaryLookup::setExtraDictionaries(const QVector<ExtraDictionary> &extras) {
  m_extraDicts = extras;
}

void DictionaryLookup::setNameDictionary(EdictDictionary *dict) {
  m_nameDict = dict;
  // Enable/disable the Names checkbox based on availability
  if (m_namesCheckBox) {
    m_namesCheckBox->setEnabled(dict != nullptr);
    if (dict) {
      m_namesCheckBox->setToolTip(
          tr("Include ENAMDICT name search (%1 entries)")
              .arg(dict->entryCount()));
    } else {
      m_namesCheckBox->setToolTip(tr("ENAMDICT not loaded"));
    }
  }
}

void DictionaryLookup::setSearchText(const QString &text) {
  if (m_searchField) {
    m_searchField->setText(text);
    // Auto-search when text is pre-filled
    if (!text.isEmpty()) {
      performSearch();
    }
  }
}

/**
 * @brief Perform a dictionary search
 *
 * Searches the EDICT dictionary using the selected search mode
 * (Contains, Begins With, Ends With, or Exact Match).
 *
 * If the Names checkbox is checked and ENAMDICT is loaded,
 * name results are appended in a separate section.
 *
 * Results are displayed as: KANJI [reading] — meaning
 */
void DictionaryLookup::performSearch() {
  if (!m_dict && !m_nameDict && m_extraDicts.isEmpty()) {
    m_statusLabel->setText(
        tr("No enabled dictionaries — check Tools → Dictionaries... or place 'edict' beside the executable"));
    return;
  }

  QString query = m_searchField->text().trimmed();
  if (query.isEmpty()) {
    m_resultsList->clear();
    m_statusLabel->setText(tr("Enter a search term"));
    return;
  }

  m_resultsList->clear();
  QApplication::setOverrideCursor(Qt::WaitCursor);

  // Map combo box selection to EdictDictionary::SearchMode
  int modeIndex = m_searchModeCombo ? m_searchModeCombo->currentIndex() : 0;
  EdictDictionary::SearchMode edictMode;
  switch (modeIndex) {
  case SEARCH_BEGINS_WITH: edictMode = EdictDictionary::SEARCH_BEGINS_WITH; break;
  case SEARCH_ENDS_WITH:   edictMode = EdictDictionary::SEARCH_ENDS_WITH;   break;
  case SEARCH_EXACT:       edictMode = EdictDictionary::SEARCH_EXACT;       break;
  case SEARCH_CONTAINS:
  default:                 edictMode = EdictDictionary::SEARCH_CONTAINS;    break;
  }

  int edictCount = 0;
  int nameCount = 0;

  // --- EDICT results ---
  if (m_dict) {
    QVector<DictionaryEntry> results = m_dict->search(query, edictMode, m_maxResults);
    edictCount = results.size();

    for (const DictionaryEntry &entry : results) {
      // Format: KANJI [reading] — meaning
      QString display;
      if (entry.kanji != entry.reading) {
        display = QString("%1 [%2] — %3")
                      .arg(entry.kanji, entry.reading, entry.meaning);
      } else {
        // Kana-only entry
        display = QString("%1 — %2").arg(entry.kanji, entry.meaning);
      }

      QListWidgetItem *item = new QListWidgetItem(display, m_resultsList);
      // Store the kanji text in UserRole for insertion
      item->setData(Qt::UserRole, entry.kanji);
    }
  }

  // --- Custom enabled dictionaries ---
  for (const ExtraDictionary &extra : m_extraDicts) {
    if (!extra.dict) continue;
    QVector<DictionaryEntry> extraResults =
        extra.dict->search(query, edictMode, m_maxResults);
    if (extraResults.isEmpty()) continue;

    edictCount += extraResults.size();

    QListWidgetItem *header = new QListWidgetItem(
        QString::fromUtf8("━━━ %1 ━━━").arg(extra.name), m_resultsList);
    header->setFlags(Qt::NoItemFlags);
    QFont headerFont = header->font();
    headerFont.setBold(true);
    header->setFont(headerFont);
    header->setForeground(QColor(40, 120, 90));

    for (const DictionaryEntry &entry : extraResults) {
      QString display;
      if (entry.kanji != entry.reading) {
        display = QString("%1 [%2] — %3")
                      .arg(entry.kanji, entry.reading, entry.meaning);
      } else {
        display = QString("%1 — %2").arg(entry.kanji, entry.meaning);
      }
      QListWidgetItem *item = new QListWidgetItem(display, m_resultsList);
      item->setData(Qt::UserRole, entry.kanji);
    }
  }

  // --- ENAMDICT results ---
  bool searchNames = m_namesCheckBox && m_namesCheckBox->isChecked();
  if (searchNames && m_nameDict) {
    QVector<DictionaryEntry> nameResults = m_nameDict->search(query, edictMode, m_maxResults);
    nameCount = nameResults.size();

    if (!nameResults.isEmpty()) {
      // Add a separator header for name results
      QListWidgetItem *header = new QListWidgetItem(
          tr("━━━ Names (ENAMDICT) ━━━"), m_resultsList);
      header->setFlags(Qt::NoItemFlags);  // non-selectable
      QFont headerFont = header->font();
      headerFont.setBold(true);
      header->setFont(headerFont);
      header->setForeground(QColor(100, 100, 180));

      for (const DictionaryEntry &entry : nameResults) {
        QString display;
        if (entry.kanji != entry.reading) {
          display = QString("%1 [%2] — %3")
                        .arg(entry.kanji, entry.reading, entry.meaning);
        } else {
          display = QString("%1 — %2").arg(entry.kanji, entry.meaning);
        }

        QListWidgetItem *item = new QListWidgetItem(display, m_resultsList);
        item->setData(Qt::UserRole, entry.kanji);
      }
    }
  }

  QApplication::restoreOverrideCursor();

  // Build status text
  QString status;
  if (searchNames && m_nameDict) {
    status = tr("%1 word(s), %2 name(s) found")
                 .arg(edictCount).arg(nameCount);
  } else {
    status = tr("%1 result(s) found").arg(edictCount);
  }
  m_statusLabel->setText(status);
}

/**
 * @brief Handle double-click on a result entry
 *
 * Emits insertRequested() with the kanji text so the main window
 * can insert it into the editor.
 */
void DictionaryLookup::onItemDoubleClicked() {
  QListWidgetItem *item = m_resultsList->currentItem();
  if (item) {
    QString kanji = item->data(Qt::UserRole).toString();
    if (!kanji.isEmpty()) {
      emit insertRequested(kanji);
    }
  }
}
