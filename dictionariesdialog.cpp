//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Dictionaries Configuration Dialog               //
//                                                                   //
//===================================================================//

#include "dictionariesdialog.h"
#include <QCoreApplication>
#include <QFileDialog>
#include <QFileInfo>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QSettings>
#include <QVBoxLayout>

DictionariesDialog::DictionariesDialog(
    const QVector<DictionaryConfigEntry> &entries, QWidget *parent)
    : QDialog(parent),
      m_entries(entries),
      m_populating(false) {
  setWindowTitle(tr("Dictionaries"));
  setMinimumSize(680, 420);
  resize(740, 460);

  setupUi();
  populateTree();
  updateButtonStates();
}

DictionariesDialog::~DictionariesDialog() {}

//-------------------------------------------------------------------
//  Static QSettings persistence
//-------------------------------------------------------------------

QVector<DictionaryConfigEntry> DictionariesDialog::loadConfig() {
  QSettings settings("JWPce", "JWPQt");
  QVector<DictionaryConfigEntry> list;

  // 1. Built-in EDICT
  DictionaryConfigEntry edict;
  edict.id = "edict";
  edict.name = QObject::tr("EDICT (Main Japanese-English)");
  edict.kind = DictionaryConfigEntry::KIND_EDICT;
  edict.enabled = settings.value("dict/edictEnabled", true).toBool();
  edict.path = settings.value("paths/edict").toString().trimmed();
  list.append(edict);

  // 2. Built-in ENAMDICT
  DictionaryConfigEntry enamdict;
  enamdict.id = "enamdict";
  enamdict.name = QObject::tr("ENAMDICT (Proper Names)");
  enamdict.kind = DictionaryConfigEntry::KIND_NAMES;
  enamdict.enabled = settings.value("dict/enamdictEnabled", true).toBool();
  enamdict.path = settings.value("paths/enamdict").toString().trimmed();
  list.append(enamdict);

  // 3. Built-in WNN conversion dictionary
  DictionaryConfigEntry wnn;
  wnn.id = "wnn";
  wnn.name = QObject::tr("WNN (Kana-to-Kanji Conversion)");
  wnn.kind = DictionaryConfigEntry::KIND_WNN;
  wnn.enabled = settings.value("dict/wnnEnabled", true).toBool();
  wnn.path = settings.value("paths/wnnDat").toString().trimmed();
  list.append(wnn);

  // 4. Custom user-added EDICT-format dictionaries
  int customCount = settings.beginReadArray("dict/customDictionaries");
  for (int i = 0; i < customCount; ++i) {
    settings.setArrayIndex(i);
    QString path = settings.value("path").toString().trimmed();
    if (path.isEmpty()) continue;

    DictionaryConfigEntry custom;
    custom.id = QString("custom_%1").arg(i);
    custom.name = settings.value("name").toString().trimmed();
    if (custom.name.isEmpty()) {
      custom.name = QFileInfo(path).fileName();
    }
    custom.path = path;
    custom.kind = DictionaryConfigEntry::KIND_CUSTOM;
    custom.enabled = settings.value("enabled", true).toBool();
    list.append(custom);
  }
  settings.endArray();

  return list;
}

void DictionariesDialog::saveConfig(
    const QVector<DictionaryConfigEntry> &entries) {
  QSettings settings("JWPce", "JWPQt");

  QVector<DictionaryConfigEntry> customEntries;
  for (const DictionaryConfigEntry &entry : entries) {
    if (entry.kind == DictionaryConfigEntry::KIND_EDICT) {
      settings.setValue("dict/edictEnabled", entry.enabled);
      if (entry.path.trimmed().isEmpty()) {
        settings.remove("paths/edict");
      } else {
        settings.setValue("paths/edict", entry.path.trimmed());
      }
    } else if (entry.kind == DictionaryConfigEntry::KIND_NAMES) {
      settings.setValue("dict/enamdictEnabled", entry.enabled);
      if (entry.path.trimmed().isEmpty()) {
        settings.remove("paths/enamdict");
      } else {
        settings.setValue("paths/enamdict", entry.path.trimmed());
      }
    } else if (entry.kind == DictionaryConfigEntry::KIND_WNN) {
      settings.setValue("dict/wnnEnabled", entry.enabled);
      if (entry.path.trimmed().isEmpty()) {
        settings.remove("paths/wnnDat");
      } else {
        settings.setValue("paths/wnnDat", entry.path.trimmed());
      }
    } else if (entry.kind == DictionaryConfigEntry::KIND_CUSTOM) {
      customEntries.append(entry);
    }
  }

  settings.beginWriteArray("dict/customDictionaries", customEntries.size());
  for (int i = 0; i < customEntries.size(); ++i) {
    settings.setArrayIndex(i);
    settings.setValue("name", customEntries[i].name);
    settings.setValue("path", customEntries[i].path);
    settings.setValue("enabled", customEntries[i].enabled);
  }
  settings.endArray();
}

//-------------------------------------------------------------------
//  UI Setup
//-------------------------------------------------------------------

void DictionariesDialog::setupUi() {
  QVBoxLayout *mainLayout = new QVBoxLayout(this);

  m_hintLabel = new QLabel(
      tr("Check or uncheck dictionaries to enable or disable them. "
         "Disabled dictionaries are skipped during startup and searches."),
      this);
  m_hintLabel->setWordWrap(true);
  mainLayout->addWidget(m_hintLabel);

  QHBoxLayout *bodyLayout = new QHBoxLayout();

  m_tree = new QTreeWidget(this);
  m_tree->setColumnCount(4);
  m_tree->setHeaderLabels(
      {tr("Dictionary"), tr("Type"), tr("Status"), tr("File / Path")});
  m_tree->setRootIsDecorated(false);
  m_tree->setAlternatingRowColors(true);
  m_tree->setSelectionMode(QAbstractItemView::SingleSelection);
  m_tree->header()->setStretchLastSection(true);
  m_tree->setColumnWidth(0, 220);
  m_tree->setColumnWidth(1, 95);
  m_tree->setColumnWidth(2, 140);

  connect(m_tree, &QTreeWidget::itemChanged,
          this, &DictionariesDialog::onItemChanged);
  connect(m_tree, &QTreeWidget::itemSelectionChanged,
          this, &DictionariesDialog::onSelectionChanged);

  bodyLayout->addWidget(m_tree, 1);

  // Right-side action buttons
  QVBoxLayout *btnCol = new QVBoxLayout();
  btnCol->setSpacing(6);

  m_addBtn = new QPushButton(tr("&Add..."), this);
  m_addBtn->setToolTip(tr("Add a custom EDICT-format dictionary file"));
  connect(m_addBtn, &QPushButton::clicked, this, &DictionariesDialog::onAddCustom);
  btnCol->addWidget(m_addBtn);

  m_removeBtn = new QPushButton(tr("&Remove"), this);
  m_removeBtn->setToolTip(tr("Remove the selected custom dictionary"));
  connect(m_removeBtn, &QPushButton::clicked,
          this, &DictionariesDialog::onRemoveCustom);
  btnCol->addWidget(m_removeBtn);

  btnCol->addSpacing(8);

  m_browseBtn = new QPushButton(tr("&Path..."), this);
  m_browseBtn->setToolTip(tr("Select dictionary file path"));
  connect(m_browseBtn, &QPushButton::clicked,
          this, &DictionariesDialog::onBrowsePath);
  btnCol->addWidget(m_browseBtn);

  m_resetPathBtn = new QPushButton(tr("Auto Path"), this);
  m_resetPathBtn->setToolTip(tr("Reset built-in dictionary to auto-detect"));
  connect(m_resetPathBtn, &QPushButton::clicked,
          this, &DictionariesDialog::onResetPath);
  btnCol->addWidget(m_resetPathBtn);

  btnCol->addSpacing(8);

  m_upBtn = new QPushButton(tr("Move &Up"), this);
  connect(m_upBtn, &QPushButton::clicked, this, &DictionariesDialog::onMoveUp);
  btnCol->addWidget(m_upBtn);

  m_downBtn = new QPushButton(tr("Move &Down"), this);
  connect(m_downBtn, &QPushButton::clicked, this, &DictionariesDialog::onMoveDown);
  btnCol->addWidget(m_downBtn);

  btnCol->addSpacing(8);

  m_enableAllBtn = new QPushButton(tr("Enable All"), this);
  connect(m_enableAllBtn, &QPushButton::clicked,
          this, &DictionariesDialog::onEnableAll);
  btnCol->addWidget(m_enableAllBtn);

  m_disableAllBtn = new QPushButton(tr("Disable All"), this);
  connect(m_disableAllBtn, &QPushButton::clicked,
          this, &DictionariesDialog::onDisableAll);
  btnCol->addWidget(m_disableAllBtn);

  btnCol->addStretch();
  bodyLayout->addLayout(btnCol);

  mainLayout->addLayout(bodyLayout, 1);

  m_buttonBox = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Apply | QDialogButtonBox::Cancel,
      this);
  connect(m_buttonBox, &QDialogButtonBox::accepted,
          this, &DictionariesDialog::onAccept);
  connect(m_buttonBox, &QDialogButtonBox::rejected,
          this, &QDialog::reject);
  connect(m_buttonBox->button(QDialogButtonBox::Apply), &QPushButton::clicked,
          this, &DictionariesDialog::onApply);
  mainLayout->addWidget(m_buttonBox);
}

void DictionariesDialog::populateTree() {
  m_populating = true;
  int selectedRow = currentRowIndex();
  m_tree->clear();

  for (int i = 0; i < m_entries.size(); ++i) {
    const DictionaryConfigEntry &e = m_entries[i];
    QTreeWidgetItem *item = new QTreeWidgetItem(m_tree);
    item->setFlags(item->flags() | Qt::ItemIsUserCheckable);
    item->setCheckState(0, e.enabled ? Qt::Checked : Qt::Unchecked);
    item->setText(0, e.name);
    item->setData(0, Qt::UserRole, i);

    QString typeStr;
    switch (e.kind) {
    case DictionaryConfigEntry::KIND_EDICT:  typeStr = tr("EDICT"); break;
    case DictionaryConfigEntry::KIND_NAMES:  typeStr = tr("Names"); break;
    case DictionaryConfigEntry::KIND_WNN:    typeStr = tr("Conversion"); break;
    case DictionaryConfigEntry::KIND_CUSTOM: typeStr = tr("Custom"); break;
    }
    item->setText(1, typeStr);

    QString statusStr;
    if (!e.enabled) {
      statusStr = tr("Disabled");
      item->setForeground(2, QColor("#777"));
    } else if (e.loaded) {
      if (e.entryCount > 0) {
        statusStr = tr("Loaded (%1)").arg(e.entryCount);
      } else {
        statusStr = tr("Loaded");
      }
      item->setForeground(2, QColor("#1a7f37"));
    } else {
      statusStr = tr("Not loaded");
      item->setForeground(2, QColor("#9a6700"));
    }
    item->setText(2, statusStr);

    QString pathDisplay = e.path;
    if (pathDisplay.isEmpty()) {
      pathDisplay = e.resolvedPath.isEmpty()
                        ? tr("(Auto-detect)")
                        : tr("(Auto) %1").arg(e.resolvedPath);
    }
    item->setText(3, pathDisplay);
    item->setToolTip(3, pathDisplay);
  }

  if (selectedRow >= 0 && selectedRow < m_tree->topLevelItemCount()) {
    m_tree->setCurrentItem(m_tree->topLevelItem(selectedRow));
  }

  m_populating = false;
  updateButtonStates();
}

int DictionariesDialog::currentRowIndex() const {
  QTreeWidgetItem *cur = m_tree->currentItem();
  if (!cur) return -1;
  return cur->data(0, Qt::UserRole).toInt();
}

void DictionariesDialog::updateButtonStates() {
  int idx = currentRowIndex();
  bool hasSel = (idx >= 0 && idx < m_entries.size());
  bool isCustom = hasSel && (m_entries[idx].kind == DictionaryConfigEntry::KIND_CUSTOM);

  m_removeBtn->setEnabled(isCustom);
  m_browseBtn->setEnabled(hasSel);
  m_resetPathBtn->setEnabled(hasSel && !isCustom && !m_entries[idx].path.isEmpty());

  // Allow reordering custom entries among themselves
  int firstCustom = -1;
  for (int i = 0; i < m_entries.size(); ++i) {
    if (m_entries[i].kind == DictionaryConfigEntry::KIND_CUSTOM) {
      firstCustom = i;
      break;
    }
  }
  m_upBtn->setEnabled(isCustom && firstCustom >= 0 && idx > firstCustom);
  m_downBtn->setEnabled(isCustom && idx < m_entries.size() - 1);
}

void DictionariesDialog::onItemChanged(QTreeWidgetItem *item, int column) {
  if (m_populating || !item || column != 0) return;

  int idx = item->data(0, Qt::UserRole).toInt();
  if (idx < 0 || idx >= m_entries.size()) return;

  bool checked = (item->checkState(0) == Qt::Checked);
  m_entries[idx].enabled = checked;

  // Refresh status text immediately
  m_populating = true;
  if (!checked) {
    item->setText(2, tr("Disabled"));
    item->setForeground(2, QColor("#777"));
  } else if (m_entries[idx].loaded) {
    item->setText(2, m_entries[idx].entryCount > 0
                         ? tr("Loaded (%1)").arg(m_entries[idx].entryCount)
                         : tr("Loaded"));
    item->setForeground(2, QColor("#1a7f37"));
  } else {
    item->setText(2, tr("Not loaded"));
    item->setForeground(2, QColor("#9a6700"));
  }
  m_populating = false;
}

void DictionariesDialog::onSelectionChanged() {
  updateButtonStates();
}

void DictionariesDialog::onAddCustom() {
  QString fileName = QFileDialog::getOpenFileName(
      this, tr("Add EDICT-Format Dictionary"),
      QCoreApplication::applicationDirPath(),
      tr("Dictionary Files (edict* enamdict* *.dict *.dic *.txt);;All Files (*)"));
  if (fileName.isEmpty()) return;

  QString defaultName = QFileInfo(fileName).completeBaseName();
  if (defaultName.isEmpty()) {
    defaultName = QFileInfo(fileName).fileName();
  }

  bool ok = false;
  QString name = QInputDialog::getText(
      this, tr("Dictionary Name"),
      tr("Display name for this dictionary:"), QLineEdit::Normal,
      defaultName, &ok);
  if (!ok || name.trimmed().isEmpty()) {
    if (!ok) return;
    name = defaultName;
  }

  DictionaryConfigEntry custom;
  custom.id = QString("custom_%1").arg(m_entries.size());
  custom.name = name.trimmed();
  custom.path = fileName;
  custom.kind = DictionaryConfigEntry::KIND_CUSTOM;
  custom.enabled = true;
  m_entries.append(custom);

  populateTree();
  m_tree->setCurrentItem(m_tree->topLevelItem(m_entries.size() - 1));
}

void DictionariesDialog::onRemoveCustom() {
  int idx = currentRowIndex();
  if (idx < 0 || idx >= m_entries.size()) return;
  if (m_entries[idx].kind != DictionaryConfigEntry::KIND_CUSTOM) return;

  m_entries.removeAt(idx);
  populateTree();
}

void DictionariesDialog::onBrowsePath() {
  int idx = currentRowIndex();
  if (idx < 0 || idx >= m_entries.size()) return;

  QString start = m_entries[idx].path;
  if (start.isEmpty()) start = QCoreApplication::applicationDirPath();

  QString filter = tr("Dictionary Files (*);;All Files (*)");
  if (m_entries[idx].kind == DictionaryConfigEntry::KIND_WNN) {
    filter = tr("WNN Data (wnn.dat *.dat);;All Files (*)");
  }

  QString fileName = QFileDialog::getOpenFileName(
      this, tr("Select Dictionary File"), start, filter);
  if (fileName.isEmpty()) return;

  m_entries[idx].path = fileName;
  m_entries[idx].loaded = false;
  m_entries[idx].entryCount = 0;
  populateTree();
}

void DictionariesDialog::onResetPath() {
  int idx = currentRowIndex();
  if (idx < 0 || idx >= m_entries.size()) return;
  if (m_entries[idx].kind == DictionaryConfigEntry::KIND_CUSTOM) return;

  m_entries[idx].path.clear();
  m_entries[idx].loaded = false;
  m_entries[idx].entryCount = 0;
  populateTree();
}

void DictionariesDialog::onMoveUp() {
  int idx = currentRowIndex();
  if (idx <= 0 || idx >= m_entries.size()) return;
  if (m_entries[idx].kind != DictionaryConfigEntry::KIND_CUSTOM ||
      m_entries[idx - 1].kind != DictionaryConfigEntry::KIND_CUSTOM) {
    return;
  }

  m_entries.swapItemsAt(idx, idx - 1);
  populateTree();
  m_tree->setCurrentItem(m_tree->topLevelItem(idx - 1));
}

void DictionariesDialog::onMoveDown() {
  int idx = currentRowIndex();
  if (idx < 0 || idx >= m_entries.size() - 1) return;
  if (m_entries[idx].kind != DictionaryConfigEntry::KIND_CUSTOM ||
      m_entries[idx + 1].kind != DictionaryConfigEntry::KIND_CUSTOM) {
    return;
  }

  m_entries.swapItemsAt(idx, idx + 1);
  populateTree();
  m_tree->setCurrentItem(m_tree->topLevelItem(idx + 1));
}

void DictionariesDialog::onEnableAll() {
  for (DictionaryConfigEntry &e : m_entries) {
    e.enabled = true;
  }
  populateTree();
}

void DictionariesDialog::onDisableAll() {
  for (DictionaryConfigEntry &e : m_entries) {
    e.enabled = false;
  }
  populateTree();
}

void DictionariesDialog::onAccept() {
  saveConfig(m_entries);
  emit dictionariesUpdated();
  accept();
}

void DictionariesDialog::onApply() {
  saveConfig(m_entries);
  emit dictionariesUpdated();
}
