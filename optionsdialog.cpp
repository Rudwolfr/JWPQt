//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Options / Preferences Dialog                   //
//                                                                   //
//===================================================================//

#include "optionsdialog.h"
#include "dictionarylookup.h"
#include "filemanager.h"
#include "japanesetextedit.h"
#include <QCoreApplication>
#include <QFileDialog>
#include <QFormLayout>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QMessageBox>
#include <QSettings>
#include <QVBoxLayout>

OptionsDialog::OptionsDialog(const DictStatusInfo &statusInfo,
                             QWidget *parent)
    : QDialog(parent) {
  setWindowTitle(tr("Options"));
  setMinimumSize(520, 420);
  resize(560, 460);

  setupUi(statusInfo);
  loadSettings();
  updateFontPreview();
}

OptionsDialog::~OptionsDialog() {}

void OptionsDialog::setupUi(const DictStatusInfo &statusInfo) {
  QVBoxLayout *mainLayout = new QVBoxLayout(this);

  m_tabs = new QTabWidget(this);
  m_tabs->addTab(createGeneralTab(), tr("General"));
  m_tabs->addTab(createFontTab(), tr("Editor && Font"));
  m_tabs->addTab(createDictionaryTab(statusInfo), tr("Dictionary"));
  m_tabs->addTab(createPathsTab(), tr("Paths"));
  mainLayout->addWidget(m_tabs);

  m_buttonBox = new QDialogButtonBox(
      QDialogButtonBox::Ok | QDialogButtonBox::Apply |
          QDialogButtonBox::Cancel | QDialogButtonBox::RestoreDefaults,
      this);

  connect(m_buttonBox, &QDialogButtonBox::accepted,
          this, &OptionsDialog::onAccept);
  connect(m_buttonBox, &QDialogButtonBox::rejected,
          this, &QDialog::reject);
  connect(m_buttonBox->button(QDialogButtonBox::Apply), &QPushButton::clicked,
          this, &OptionsDialog::onApply);
  connect(m_buttonBox->button(QDialogButtonBox::RestoreDefaults),
          &QPushButton::clicked, this, &OptionsDialog::onRestoreDefaults);

  mainLayout->addWidget(m_buttonBox);
}

QWidget *OptionsDialog::createGeneralTab() {
  QWidget *tab = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(tab);

  QGroupBox *startupGroup = new QGroupBox(tr("Startup & Input Defaults"), tab);
  QFormLayout *startupForm = new QFormLayout(startupGroup);

  m_languageCombo = new QComboBox(startupGroup);
  m_languageCombo->addItem(tr("System Default"), "system");
  m_languageCombo->addItem(tr("English"), "en");
  m_languageCombo->addItem(QString::fromUtf8("Español (México)"), "es_MX");
  startupForm->addRow(tr("Interface language:"), m_languageCombo);

  m_defaultModeCombo = new QComboBox(startupGroup);
  m_defaultModeCombo->addItem(tr("Kanji (Romaji → Kana/Kanji)"),
                              JapaneseTextEdit::MODE_KANJI);
  m_defaultModeCombo->addItem(tr("ASCII (English)"),
                              JapaneseTextEdit::MODE_ASCII);
  m_defaultModeCombo->addItem(tr("JASCII (Katakana)"),
                              JapaneseTextEdit::MODE_JASCII);
  startupForm->addRow(tr("Default input mode:"), m_defaultModeCombo);

  m_defaultSaveTypeCombo = new QComboBox(startupGroup);
  m_defaultSaveTypeCombo->addItem(tr("UTF-8"), FileManager::FILETYPE_UTF8);
  m_defaultSaveTypeCombo->addItem(tr("JWP Format (.jwp)"), FileManager::FILETYPE_JWP);
  m_defaultSaveTypeCombo->addItem(tr("Shift-JIS"), FileManager::FILETYPE_SJS);
  m_defaultSaveTypeCombo->addItem(tr("EUC-JP"), FileManager::FILETYPE_EUC);
  startupForm->addRow(tr("Default save encoding:"), m_defaultSaveTypeCombo);

  m_openKanjiInfoCheck = new QCheckBox(
      tr("Open Kanji Info panel automatically on startup"), startupGroup);
  startupForm->addRow(QString(), m_openKanjiInfoCheck);

  layout->addWidget(startupGroup);

  QGroupBox *kanjiBarGroup = new QGroupBox(tr("Kanji Bar"), tab);
  QHBoxLayout *kanjiBarLayout = new QHBoxLayout(kanjiBarGroup);

  QLabel *histInfo = new QLabel(
      tr("Clear the recently converted / inserted kanji strip."), kanjiBarGroup);
  histInfo->setWordWrap(true);
  kanjiBarLayout->addWidget(histInfo, 1);

  m_clearRecentBtn = new QPushButton(tr("Clear Recent Kanji"), kanjiBarGroup);
  connect(m_clearRecentBtn, &QPushButton::clicked, this, [this]() {
    emit clearRecentKanjiRequested();
    QMessageBox::information(this, tr("Kanji Bar"),
                             tr("Recent kanji history cleared."));
  });
  kanjiBarLayout->addWidget(m_clearRecentBtn);

  layout->addWidget(kanjiBarGroup);
  layout->addStretch();
  return tab;
}

QWidget *OptionsDialog::createFontTab() {
  QWidget *tab = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(tab);

  QGroupBox *fontGroup = new QGroupBox(tr("Editor Font"), tab);
  QFormLayout *fontForm = new QFormLayout(fontGroup);

  m_fontCombo = new QFontComboBox(fontGroup);
  connect(m_fontCombo, &QFontComboBox::currentFontChanged,
          this, &OptionsDialog::updateFontPreview);
  fontForm->addRow(tr("Font family:"), m_fontCombo);

  m_fontSizeSpin = new QSpinBox(fontGroup);
  m_fontSizeSpin->setRange(8, 48);
  m_fontSizeSpin->setSuffix(tr(" pt"));
  connect(m_fontSizeSpin, QOverload<int>::of(&QSpinBox::valueChanged),
          this, &OptionsDialog::updateFontPreview);
  fontForm->addRow(tr("Font size:"), m_fontSizeSpin);

  m_fontPreviewLabel = new QLabel(
      QString::fromUtf8("日本語テスト — Kanji 漢字 ひらがな カタカナ ABC 123"),
      fontGroup);
  m_fontPreviewLabel->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
  m_fontPreviewLabel->setAlignment(Qt::AlignCenter);
  m_fontPreviewLabel->setMinimumHeight(54);
  m_fontPreviewLabel->setWordWrap(true);
  fontForm->addRow(tr("Preview:"), m_fontPreviewLabel);

  layout->addWidget(fontGroup);

  QGroupBox *editorGroup = new QGroupBox(tr("Editing"), tab);
  QFormLayout *editorForm = new QFormLayout(editorGroup);

  m_undoLimitSpin = new QSpinBox(editorGroup);
  m_undoLimitSpin->setRange(10, 1000);
  m_undoLimitSpin->setSingleStep(10);
  m_undoLimitSpin->setSuffix(tr(" actions"));
  editorForm->addRow(tr("Undo history limit:"), m_undoLimitSpin);

  layout->addWidget(editorGroup);
  layout->addStretch();
  return tab;
}

QWidget *OptionsDialog::createDictionaryTab(const DictStatusInfo &statusInfo) {
  QWidget *tab = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(tab);

  QGroupBox *lookupGroup = new QGroupBox(tr("Dictionary Lookup Defaults"), tab);
  QFormLayout *lookupForm = new QFormLayout(lookupGroup);

  m_dictMatchModeCombo = new QComboBox(lookupGroup);
  m_dictMatchModeCombo->addItem(tr("Contains"), DictionaryLookup::SEARCH_CONTAINS);
  m_dictMatchModeCombo->addItem(tr("Begins with"), DictionaryLookup::SEARCH_BEGINS_WITH);
  m_dictMatchModeCombo->addItem(tr("Ends with"), DictionaryLookup::SEARCH_ENDS_WITH);
  m_dictMatchModeCombo->addItem(tr("Exact match"), DictionaryLookup::SEARCH_EXACT);
  lookupForm->addRow(tr("Default match mode:"), m_dictMatchModeCombo);

  m_dictMaxResultsSpin = new QSpinBox(lookupGroup);
  m_dictMaxResultsSpin->setRange(20, 2000);
  m_dictMaxResultsSpin->setSingleStep(20);
  m_dictMaxResultsSpin->setSuffix(tr(" entries"));
  lookupForm->addRow(tr("Max results per search:"), m_dictMaxResultsSpin);

  m_dictNamesDefaultCheck = new QCheckBox(
      tr("Include ENAMDICT names by default"), lookupGroup);
  lookupForm->addRow(QString(), m_dictNamesDefaultCheck);

  m_dictAutoLoadCheck = new QCheckBox(
      tr("Automatically load dictionaries on startup"), lookupGroup);
  lookupForm->addRow(QString(), m_dictAutoLoadCheck);

  layout->addWidget(lookupGroup);

  QGroupBox *statusGroup = new QGroupBox(tr("Enabled & Loaded Dictionaries"), tab);
  QVBoxLayout *statusLayout = new QVBoxLayout(statusGroup);

  m_enableEdictCheck = new QCheckBox(
      tr("Enable EDICT (Main Japanese-English dictionary)"), statusGroup);
  m_enableEnamdictCheck = new QCheckBox(
      tr("Enable ENAMDICT (Proper names dictionary)"), statusGroup);
  m_enableWnnCheck = new QCheckBox(
      tr("Enable WNN (Kana-to-Kanji conversion)"), statusGroup);

  statusLayout->addWidget(m_enableEdictCheck);
  statusLayout->addWidget(m_enableEnamdictCheck);
  statusLayout->addWidget(m_enableWnnCheck);

  QStringList lines;
  lines << tr("EDICT: %1")
               .arg(statusInfo.edictEntries > 0
                        ? tr("%1 entries").arg(statusInfo.edictEntries)
                        : tr("Not loaded"));
  lines << tr("ENAMDICT: %1")
               .arg(statusInfo.enamdictEntries > 0
                        ? tr("%1 entries").arg(statusInfo.enamdictEntries)
                        : tr("Not loaded"));
  lines << tr("WNN Conversion: %1")
               .arg(statusInfo.wnnLoaded ? tr("Loaded") : tr("Not loaded"));
  lines << tr("Kanji Info (kanjinfo.dat): %1")
               .arg(statusInfo.kanjiInfoLoaded ? tr("Loaded") : tr("Not loaded"));

  m_dictStatusLabel = new QLabel(lines.join("\n"), statusGroup);
  m_dictStatusLabel->setStyleSheet("color: #444; margin-top: 4px;");
  statusLayout->addWidget(m_dictStatusLabel);

  QHBoxLayout *btnRow = new QHBoxLayout();
  m_reloadDictsBtn = new QPushButton(tr("Reload Dictionaries Now"), statusGroup);
  connect(m_reloadDictsBtn, &QPushButton::clicked, this, [this]() {
    saveSettings();
    emit reloadDictionariesRequested();
  });
  btnRow->addWidget(m_reloadDictsBtn);

  m_manageDictsBtn = new QPushButton(tr("Manage Dictionaries..."), statusGroup);
  connect(m_manageDictsBtn, &QPushButton::clicked,
          this, &OptionsDialog::manageDictionariesRequested);
  btnRow->addWidget(m_manageDictsBtn);
  btnRow->addStretch();

  statusLayout->addLayout(btnRow);

  layout->addWidget(statusGroup);
  layout->addStretch();
  return tab;
}

QWidget *OptionsDialog::createPathsTab() {
  QWidget *tab = new QWidget(this);
  QVBoxLayout *layout = new QVBoxLayout(tab);

  QLabel *note = new QLabel(
      tr("Leave a field blank to auto-detect from standard locations "
         "(application directory, dict/ subfolder, user home, etc.)."),
      tab);
  note->setWordWrap(true);
  note->setStyleSheet("color: #555;");
  layout->addWidget(note);

  QGroupBox *pathsGroup = new QGroupBox(tr("Dictionary & Database Paths"), tab);
  QFormLayout *form = new QFormLayout(pathsGroup);

  auto makePathRow = [this](QLineEdit *&edit,
                            const QString &placeholder,
                            void (OptionsDialog::*browseSlot)()) -> QWidget * {
    QWidget *row = new QWidget(this);
    QHBoxLayout *h = new QHBoxLayout(row);
    h->setContentsMargins(0, 0, 0, 0);
    h->setSpacing(4);

    edit = new QLineEdit(row);
    edit->setPlaceholderText(placeholder);
    edit->setClearButtonEnabled(true);
    h->addWidget(edit, 1);

    QPushButton *browseBtn = new QPushButton(tr("Browse..."), row);
    connect(browseBtn, &QPushButton::clicked, this, browseSlot);
    h->addWidget(browseBtn);
    return row;
  };

  form->addRow(tr("Dictionary folder:"),
               makePathRow(m_dictDirEdit, tr("Auto-detect"),
                           &OptionsDialog::browseDictDir));
  form->addRow(tr("EDICT file:"),
               makePathRow(m_edictPathEdit, tr("Auto-detect (edict / edict2)"),
                           &OptionsDialog::browseEdictFile));
  form->addRow(tr("ENAMDICT file:"),
               makePathRow(m_enamdictPathEdit, tr("Auto-detect (enamdict)"),
                           &OptionsDialog::browseEnamdictFile));
  form->addRow(tr("kanjinfo.dat:"),
               makePathRow(m_kanjiInfoPathEdit, tr("Auto-detect (kanjinfo.dat)"),
                           &OptionsDialog::browseKanjiInfoFile));

  layout->addWidget(pathsGroup);
  layout->addStretch();
  return tab;
}

void OptionsDialog::loadSettings() {
  QSettings settings("JWPce", "JWPQt");

  // General
  m_origLanguage = settings.value("ui/language", "system").toString();
  int langIdx = m_languageCombo->findData(m_origLanguage);
  m_languageCombo->setCurrentIndex(langIdx >= 0 ? langIdx : 0);

  int defaultMode = settings.value("editor/defaultInputMode",
                                   JapaneseTextEdit::MODE_ASCII).toInt();
  int modeIdx = m_defaultModeCombo->findData(defaultMode);
  m_defaultModeCombo->setCurrentIndex(modeIdx >= 0 ? modeIdx : 1);

  int defaultSaveType = settings.value("file/defaultSaveType",
                                       FileManager::FILETYPE_UTF8).toInt();
  int saveIdx = m_defaultSaveTypeCombo->findData(defaultSaveType);
  m_defaultSaveTypeCombo->setCurrentIndex(saveIdx >= 0 ? saveIdx : 0);

  m_openKanjiInfoCheck->setChecked(
      settings.value("ui/openKanjiInfoOnStart", false).toBool());

  // Font & Editor
  QString fontFamily = settings.value("editor/fontFamily", "Monospace").toString();
  int fontSize = settings.value("editor/fontSize", 12).toInt();
  m_fontCombo->setCurrentFont(QFont(fontFamily));
  m_fontSizeSpin->setValue(qBound(8, fontSize, 48));
  m_undoLimitSpin->setValue(
      qBound(10, settings.value("editor/undoLimit", 100).toInt(), 1000));

  // Dictionary
  int matchMode = settings.value("dict/defaultSearchMode",
                                 DictionaryLookup::SEARCH_CONTAINS).toInt();
  int matchIdx = m_dictMatchModeCombo->findData(matchMode);
  m_dictMatchModeCombo->setCurrentIndex(matchIdx >= 0 ? matchIdx : 0);

  m_dictMaxResultsSpin->setValue(
      qBound(20, settings.value("dict/maxResults", 200).toInt(), 2000));
  m_dictNamesDefaultCheck->setChecked(
      settings.value("dict/searchNamesDefault", false).toBool());
  m_dictAutoLoadCheck->setChecked(
      settings.value("dict/autoLoad", true).toBool());

  m_origEdictEnabled = settings.value("dict/edictEnabled", true).toBool();
  m_origEnamdictEnabled = settings.value("dict/enamdictEnabled", true).toBool();
  m_origWnnEnabled = settings.value("dict/wnnEnabled", true).toBool();
  m_enableEdictCheck->setChecked(m_origEdictEnabled);
  m_enableEnamdictCheck->setChecked(m_origEnamdictEnabled);
  m_enableWnnCheck->setChecked(m_origWnnEnabled);

  // Paths
  m_origDictDir = settings.value("paths/dictDir").toString();
  m_origEdictPath = settings.value("paths/edict").toString();
  m_origEnamdictPath = settings.value("paths/enamdict").toString();
  m_origKanjiInfoPath = settings.value("paths/kanjinfo").toString();

  m_dictDirEdit->setText(m_origDictDir);
  m_edictPathEdit->setText(m_origEdictPath);
  m_enamdictPathEdit->setText(m_origEnamdictPath);
  m_kanjiInfoPathEdit->setText(m_origKanjiInfoPath);
}

bool OptionsDialog::saveSettings() {
  QSettings settings("JWPce", "JWPQt");

  // General
  QString newLanguage = m_languageCombo->currentData().toString();
  settings.setValue("ui/language", newLanguage);
  bool langChanged = (newLanguage != m_origLanguage);
  m_origLanguage = newLanguage;

  settings.setValue("editor/defaultInputMode", m_defaultModeCombo->currentData().toInt());
  settings.setValue("file/defaultSaveType", m_defaultSaveTypeCombo->currentData().toInt());
  settings.setValue("ui/openKanjiInfoOnStart", m_openKanjiInfoCheck->isChecked());

  // Font & Editor
  settings.setValue("editor/fontFamily", m_fontCombo->currentFont().family());
  settings.setValue("editor/fontSize", m_fontSizeSpin->value());
  settings.setValue("editor/undoLimit", m_undoLimitSpin->value());

  // Dictionary
  settings.setValue("dict/defaultSearchMode", m_dictMatchModeCombo->currentData().toInt());
  settings.setValue("dict/maxResults", m_dictMaxResultsSpin->value());
  settings.setValue("dict/searchNamesDefault", m_dictNamesDefaultCheck->isChecked());
  settings.setValue("dict/autoLoad", m_dictAutoLoadCheck->isChecked());

  bool newEdictEnabled = m_enableEdictCheck->isChecked();
  bool newEnamdictEnabled = m_enableEnamdictCheck->isChecked();
  bool newWnnEnabled = m_enableWnnCheck->isChecked();
  settings.setValue("dict/edictEnabled", newEdictEnabled);
  settings.setValue("dict/enamdictEnabled", newEnamdictEnabled);
  settings.setValue("dict/wnnEnabled", newWnnEnabled);

  // Paths
  QString newDictDir = m_dictDirEdit->text().trimmed();
  QString newEdictPath = m_edictPathEdit->text().trimmed();
  QString newEnamdictPath = m_enamdictPathEdit->text().trimmed();
  QString newKanjiInfoPath = m_kanjiInfoPathEdit->text().trimmed();

  auto writeOrRemove = [&settings](const QString &key, const QString &val) {
    if (val.isEmpty()) {
      settings.remove(key);
    } else {
      settings.setValue(key, val);
    }
  };

  writeOrRemove("paths/dictDir", newDictDir);
  writeOrRemove("paths/edict", newEdictPath);
  writeOrRemove("paths/enamdict", newEnamdictPath);
  writeOrRemove("paths/kanjinfo", newKanjiInfoPath);

  bool pathsChanged = (newDictDir != m_origDictDir ||
                       newEdictPath != m_origEdictPath ||
                       newEnamdictPath != m_origEnamdictPath ||
                       newKanjiInfoPath != m_origKanjiInfoPath ||
                       newEdictEnabled != m_origEdictEnabled ||
                       newEnamdictEnabled != m_origEnamdictEnabled ||
                       newWnnEnabled != m_origWnnEnabled);

  m_origDictDir = newDictDir;
  m_origEdictPath = newEdictPath;
  m_origEnamdictPath = newEnamdictPath;
  m_origKanjiInfoPath = newKanjiInfoPath;
  m_origEdictEnabled = newEdictEnabled;
  m_origEnamdictEnabled = newEnamdictEnabled;
  m_origWnnEnabled = newWnnEnabled;

  if (langChanged) {
    emit languageChanged();
  }

  return pathsChanged;
}

void OptionsDialog::onAccept() {
  bool pathsChanged = saveSettings();
  emit settingsApplied(pathsChanged);
  accept();
}

void OptionsDialog::onApply() {
  bool pathsChanged = saveSettings();
  emit settingsApplied(pathsChanged);
}

void OptionsDialog::onRestoreDefaults() {
  m_languageCombo->setCurrentIndex(0); // System Default

  int idxMode = m_defaultModeCombo->findData(JapaneseTextEdit::MODE_ASCII);
  m_defaultModeCombo->setCurrentIndex(idxMode >= 0 ? idxMode : 1);

  int idxSave = m_defaultSaveTypeCombo->findData(FileManager::FILETYPE_UTF8);
  m_defaultSaveTypeCombo->setCurrentIndex(idxSave >= 0 ? idxSave : 0);

  m_openKanjiInfoCheck->setChecked(false);

  m_fontCombo->setCurrentFont(QFont("Monospace"));
  m_fontSizeSpin->setValue(12);
  m_undoLimitSpin->setValue(100);
  updateFontPreview();

  m_dictMatchModeCombo->setCurrentIndex(0);
  m_dictMaxResultsSpin->setValue(200);
  m_dictNamesDefaultCheck->setChecked(false);
  m_dictAutoLoadCheck->setChecked(true);
  m_enableEdictCheck->setChecked(true);
  m_enableEnamdictCheck->setChecked(true);
  m_enableWnnCheck->setChecked(true);

  m_dictDirEdit->clear();
  m_edictPathEdit->clear();
  m_enamdictPathEdit->clear();
  m_kanjiInfoPathEdit->clear();
}

void OptionsDialog::updateFontPreview() {
  QFont f = m_fontCombo->currentFont();
  f.setPointSize(m_fontSizeSpin->value());
  m_fontPreviewLabel->setFont(f);
}

void OptionsDialog::browseDictDir() {
  QString start = m_dictDirEdit->text().trimmed();
  if (start.isEmpty()) start = QCoreApplication::applicationDirPath();
  QString dir = QFileDialog::getExistingDirectory(
      this, tr("Select Dictionary Directory"), start);
  if (!dir.isEmpty()) {
    m_dictDirEdit->setText(dir);
  }
}

void OptionsDialog::browseEdictFile() {
  QString start = m_edictPathEdit->text().trimmed();
  if (start.isEmpty()) start = QCoreApplication::applicationDirPath();
  QString path = QFileDialog::getOpenFileName(
      this, tr("Select EDICT Dictionary File"), start,
      tr("EDICT Files (edict edict2 *.dict *.dic *.txt);;All Files (*)"));
  if (!path.isEmpty()) {
    m_edictPathEdit->setText(path);
  }
}

void OptionsDialog::browseEnamdictFile() {
  QString start = m_enamdictPathEdit->text().trimmed();
  if (start.isEmpty()) start = QCoreApplication::applicationDirPath();
  QString path = QFileDialog::getOpenFileName(
      this, tr("Select ENAMDICT Names Dictionary File"), start,
      tr("ENAMDICT Files (enamdict enamdict2 *.dict *.dic *.txt);;All Files (*)"));
  if (!path.isEmpty()) {
    m_enamdictPathEdit->setText(path);
  }
}

void OptionsDialog::browseKanjiInfoFile() {
  QString start = m_kanjiInfoPathEdit->text().trimmed();
  if (start.isEmpty()) start = QCoreApplication::applicationDirPath();
  QString path = QFileDialog::getOpenFileName(
      this, tr("Select kanjinfo.dat Database"), start,
      tr("Kanji Info Database (kanjinfo.dat *.dat);;All Files (*)"));
  if (!path.isEmpty()) {
    m_kanjiInfoPathEdit->setText(path);
  }
}
