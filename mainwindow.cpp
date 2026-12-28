#include "mainwindow.h"
#include "filemanager.h"
#include "kanjicountdialog.h"
#include "ui_mainwindow.h"
#include <QActionGroup>
#include <QApplication>
#include <QCloseEvent>
#include <QDockWidget>
#include <QFileDialog>
#include <QFileInfo>
#include <QKeyEvent>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QPrintDialog>
#include <QPrintPreviewDialog>
#include <QPrinter>
#include <QProcess>
#include <QProgressDialog>
#include <QSettings>
#include <QStatusBar>
#include <QTextDocument>
#include <QTimer>
#include <QToolBar>

/**
 * @brief Construct the main window
 *
 * Uses mainwindow.ui for layout, menus, toolbars, and actions.
 * Only signal connections, status bar widgets, and runtime
 * initialization are done in code.
 */
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent), ui(new Ui::MainWindow),
      m_currentFileType(FileManager::FILETYPE_UNNAMED),
      m_wnnDict(nullptr),
      m_edictDict(nullptr), m_enamdictDict(nullptr),
      m_dictLookup(nullptr),
      m_jisTable(nullptr), m_kanjiInfo(nullptr),
      m_moreInfoDialog(nullptr),
      m_radicalLookup(nullptr),
      m_kanjiBar(nullptr),
      m_findReplaceDialog(nullptr),
      m_recentFilesMenu(nullptr) {
  // Load UI from mainwindow.ui
  ui->setupUi(this);

  // The central widget is a promoted JapaneseTextEdit in the .ui
  m_textEdit = ui->textEdit;

  // Create and attach the Kanji Bar toolbar below main toolbars
  m_kanjiBar = new KanjiBar(this);
  addToolBarBreak(Qt::TopToolBarArea);
  addToolBar(Qt::TopToolBarArea, m_kanjiBar);

  // Connect widget signals to status bar, mode actions, and title updates
  connect(m_textEdit, &JapaneseTextEdit::inputModeChanged, this,
          [this](JapaneseTextEdit::InputMode mode) {
    m_statusMode->setText(m_textEdit->inputModeName());
    if (mode == JapaneseTextEdit::MODE_KANJI) {
      ui->actionModeKanji->setChecked(true);
    } else if (mode == JapaneseTextEdit::MODE_JASCII) {
      ui->actionModeJASCII->setChecked(true);
    } else {
      ui->actionModeASCII->setChecked(true);
    }
  });
  connect(m_textEdit, &JapaneseTextEdit::cursorPositionChanged,
          this, &MainWindow::updateStatusPosition);
  connect(m_textEdit, &JapaneseTextEdit::modificationChanged, this,
          [this](bool) { updateWindowTitle(); });

  // Connect Kanji Bar <-> editor conversion & quick-insert signals
  connect(m_textEdit, &JapaneseTextEdit::conversionStarted,
          m_kanjiBar, &KanjiBar::showCandidates);
  connect(m_textEdit, &JapaneseTextEdit::conversionCandidateChanged,
          m_kanjiBar, &KanjiBar::setSelectedIndex);
  connect(m_textEdit, &JapaneseTextEdit::conversionCommitted,
          this, [this](const QString &text) {
    if (m_kanjiBar) {
      m_kanjiBar->addRecentKanji(text);
      m_kanjiBar->clearConversion();
    }
  });
  connect(m_textEdit, &JapaneseTextEdit::conversionCancelled,
          m_kanjiBar, &KanjiBar::clearConversion);

  connect(m_kanjiBar, &KanjiBar::candidateSelected,
          m_textEdit, &JapaneseTextEdit::selectConversionCandidate);
  connect(m_kanjiBar, &KanjiBar::prevCandidateRequested,
          m_textEdit, &JapaneseTextEdit::previousConversionCandidate);
  connect(m_kanjiBar, &KanjiBar::nextCandidateRequested,
          m_textEdit, &JapaneseTextEdit::nextConversionCandidate);
  connect(m_kanjiBar, &KanjiBar::commitRequested,
          m_textEdit, &JapaneseTextEdit::acceptConversion);
  connect(m_kanjiBar, &KanjiBar::cancelRequested,
          m_textEdit, &JapaneseTextEdit::rejectConversion);
  connect(m_kanjiBar, &KanjiBar::kanjiInsertRequested,
          this, [this](const QString &text) {
    if (m_textEdit && !text.isEmpty()) {
      m_textEdit->setFocus();
      m_textEdit->insertTextAtCursor(text);
      if (m_kanjiBar) {
        m_kanjiBar->addRecentKanji(text);
      }
    }
  });
  connect(m_kanjiBar, &QToolBar::visibilityChanged,
          ui->actionViewKanjiBar, &QAction::setChecked);

  // Connect all .ui actions to slots
  connectActions();

  // Create status bar widgets (not handled by .ui)
  createStatusBar();

  // Set initial window size
  resize(800, 600);

  // Load settings (must come after resize/toolbars/statusBar are created)
  readSettings();

  // Auto-open Kanji Info panel if configured
  {
    QSettings settings("JWPce", "JWPQt");
    if (settings.value("ui/openKanjiInfoOnStart", false).toBool()) {
      QTimer::singleShot(50, this, &MainWindow::toolsKanjiInfo);
    }
    if (settings.value("dict/autoLoad", true).toBool()) {
      QTimer::singleShot(100, this, &MainWindow::loadDictionary);
    }
  }
}

MainWindow::~MainWindow() {
  if (m_textEdit) {
    m_textEdit->setDictionary(nullptr);
  }
  delete m_wnnDict;
  delete m_edictDict;
  delete m_enamdictDict;
  for (const LoadedCustomDict &c : m_customDicts) {
    delete c.dict;
  }
  m_customDicts.clear();
  delete ui;
}

/**
 * @brief Handle window close event
 *
 * Replaces WM_CLOSE handling in original window procedure
 */
void MainWindow::closeEvent(QCloseEvent *event) {
  if (!maybeSave()) {
    event->ignore();
    return;
  }
  writeSettings();
  event->accept();
}

/**
 * @brief Connect all .ui actions to their corresponding slots
 *
 * The actions, menus, and toolbars are created by setupUi() from
 * mainwindow.ui.  This method wires them to the C++ slot functions.
 */
void MainWindow::connectActions() {
  // ---- File ----
  connect(ui->actionNew, &QAction::triggered, this, &MainWindow::fileNew);
  connect(ui->actionOpen, &QAction::triggered, this, &MainWindow::fileOpen);
  connect(ui->actionSave, &QAction::triggered, this, &MainWindow::fileSave);
  connect(ui->actionSaveAs, &QAction::triggered,
          this, &MainWindow::fileSaveAs);
  connect(ui->actionClose, &QAction::triggered, this, &MainWindow::fileClose);
  connect(ui->actionExit, &QAction::triggered, this, &MainWindow::fileExit);

  // Print & Print Preview (added to File menu + toolbar)
  QAction *actionPrint = new QAction(QIcon::fromTheme("document-print"),
                                     tr("&Print..."), this);
  actionPrint->setShortcut(QKeySequence::Print);
  actionPrint->setStatusTip(tr("Print the current document"));
  connect(actionPrint, &QAction::triggered, this, &MainWindow::filePrint);

  QAction *actionPrintPreview = new QAction(
      QIcon::fromTheme("document-print-preview"), tr("Print Pre&view..."), this);
  actionPrintPreview->setStatusTip(tr("Preview printed pages"));
  connect(actionPrintPreview, &QAction::triggered,
          this, &MainWindow::filePrintPreview);

  m_recentFilesMenu = new QMenu(tr("Recent &Files"), this);
  ui->menuFile->insertMenu(ui->actionClose, m_recentFilesMenu);
  ui->menuFile->insertSeparator(ui->actionClose);
  ui->menuFile->insertAction(ui->actionClose, actionPrint);
  ui->menuFile->insertAction(ui->actionClose, actionPrintPreview);
  ui->menuFile->insertSeparator(ui->actionClose);
  ui->fileToolBar->addAction(actionPrint);

  // ---- Edit ----
  connect(ui->actionUndo, &QAction::triggered, this, &MainWindow::editUndo);
  connect(ui->actionRedo, &QAction::triggered, this, &MainWindow::editRedo);
  connect(ui->actionCut, &QAction::triggered, this, &MainWindow::editCut);
  connect(ui->actionCopy, &QAction::triggered, this, &MainWindow::editCopy);
  connect(ui->actionPaste, &QAction::triggered, this, &MainWindow::editPaste);
  connect(ui->actionSelectAll, &QAction::triggered,
          this, &MainWindow::editSelectAll);
  connect(ui->actionFind, &QAction::triggered, this, &MainWindow::editFind);
  connect(ui->actionReplace, &QAction::triggered,
          this, &MainWindow::editReplace);

  // JWPce Convert submenu (Hiragana / Katakana / Full-Width / Half-Width)
  QMenu *convertMenu = new QMenu(tr("&Convert"), this);
  QAction *actionToHiragana = convertMenu->addAction(tr("To &Hiragana"));
  actionToHiragana->setStatusTip(tr("Convert selected katakana or romaji to hiragana"));
  connect(actionToHiragana, &QAction::triggered,
          this, &MainWindow::editConvertToHiragana);

  QAction *actionToKatakana = convertMenu->addAction(tr("To &Katakana"));
  actionToKatakana->setStatusTip(tr("Convert selected hiragana or romaji to katakana"));
  connect(actionToKatakana, &QAction::triggered,
          this, &MainWindow::editConvertToKatakana);

  convertMenu->addSeparator();

  QAction *actionToFullWidth = convertMenu->addAction(tr("To &Full-Width (JASCII)"));
  actionToFullWidth->setStatusTip(tr("Convert selected half-width ASCII to full-width"));
  connect(actionToFullWidth, &QAction::triggered,
          this, &MainWindow::editConvertToFullWidth);

  QAction *actionToHalfWidth = convertMenu->addAction(tr("To H&alf-Width (ASCII)"));
  actionToHalfWidth->setStatusTip(tr("Convert selected full-width ASCII to half-width"));
  connect(actionToHalfWidth, &QAction::triggered,
          this, &MainWindow::editConvertToHalfWidth);

  ui->menuEdit->insertMenu(ui->actionFind, convertMenu);
  ui->menuEdit->insertSeparator(ui->actionFind);

  // ---- View ----
  connect(ui->actionViewToolbar, &QAction::triggered,
          this, &MainWindow::viewToolbar);
  connect(ui->actionViewStatusBar, &QAction::triggered,
          this, &MainWindow::viewStatusBar);
  connect(ui->actionViewKanjiBar, &QAction::triggered,
          this, &MainWindow::viewKanjiBar);

  // ---- Mode  (mutually exclusive) ----
  QActionGroup *modeGroup = new QActionGroup(this);
  modeGroup->addAction(ui->actionModeKanji);
  modeGroup->addAction(ui->actionModeASCII);
  modeGroup->addAction(ui->actionModeJASCII);

  ui->actionModeASCII->setShortcut(QKeySequence(tr("F5")));
  ui->actionModeJASCII->setShortcut(QKeySequence(tr("F6")));

  connect(ui->actionModeKanji, &QAction::triggered,
          this, &MainWindow::setModeKanji);
  connect(ui->actionModeASCII, &QAction::triggered,
          this, &MainWindow::setModeASCII);
  connect(ui->actionModeJASCII, &QAction::triggered,
          this, &MainWindow::setModeJASCII);

  // ---- Tools ----
  connect(ui->actionLoadDictionary, &QAction::triggered,
          this, &MainWindow::loadDictionaryFromFile);
  connect(ui->actionKanjiInfo, &QAction::triggered,
          this, &MainWindow::toolsKanjiInfo);
  connect(ui->actionRadicalLookup, &QAction::triggered,
          this, &MainWindow::toolsRadicalLookup);
  connect(ui->actionJISTable, &QAction::triggered,
          this, &MainWindow::toolsJISTable);
  connect(ui->actionCountKanji, &QAction::triggered,
          this, &MainWindow::toolsCountKanji);
  connect(ui->actionOptions, &QAction::triggered,
          this, &MainWindow::toolsOptions);

  // More Info action (created in code, added to Tools menu)
  QAction *actionMoreInfo = new QAction(tr("More &Info…"), this);
  actionMoreInfo->setStatusTip(tr("Show all dictionary reference fields for the current kanji"));
  ui->menuTools->insertAction(ui->actionOptions, actionMoreInfo);
  ui->menuTools->insertSeparator(ui->actionOptions);
  connect(actionMoreInfo, &QAction::triggered,
          this, &MainWindow::toolsMoreInfo);

  // Dictionary Lookup action (created in code, added to Tools menu)
  QAction *actionDictLookup = new QAction(tr("&Dictionary Lookup..."), this);
  actionDictLookup->setShortcut(QKeySequence(tr("Ctrl+D")));
  actionDictLookup->setStatusTip(tr("Open EDICT dictionary lookup panel"));
  ui->menuTools->insertAction(ui->actionLoadDictionary, actionDictLookup);

  QAction *actionLookupSel = new QAction(tr("Lookup &Selection in Dictionary"), this);
  actionLookupSel->setShortcut(QKeySequence(tr("Ctrl+Shift+D")));
  actionLookupSel->setStatusTip(tr("Look up selected text or character at cursor in Dictionary Lookup"));
  ui->menuTools->insertAction(ui->actionLoadDictionary, actionLookupSel);

  QAction *actionDictionaries = new QAction(tr("D&ictionaries..."), this);
  actionDictionaries->setStatusTip(tr("Enable, disable, or add dictionaries"));
  ui->menuTools->insertAction(ui->actionLoadDictionary, actionDictionaries);
  ui->menuTools->insertSeparator(ui->actionLoadDictionary);
  connect(actionDictLookup, &QAction::triggered,
          this, &MainWindow::toolsDictionary);
  connect(actionLookupSel, &QAction::triggered,
          this, &MainWindow::toolsLookupSelection);
  connect(actionDictionaries, &QAction::triggered,
          this, &MainWindow::toolsDictionaries);

  // ---- Help ----
  connect(ui->actionAbout, &QAction::triggered,
          this, &MainWindow::helpAbout);
}

/**
 * @brief Create status bar permanent widgets
 *
 * The .ui provides the QStatusBar shell; we add the permanent
 * mode / position / file-type labels here in code.
 */
void MainWindow::createStatusBar() {
  m_statusMode = new QLabel(tr("Kanji"));
  m_statusMode->setMinimumWidth(80);
  statusBar()->addPermanentWidget(m_statusMode);

  m_statusPosition = new QLabel(tr("Line 1, Col 1"));
  m_statusPosition->setMinimumWidth(120);
  statusBar()->addPermanentWidget(m_statusPosition);

  m_statusFileType = new QLabel(tr("Unnamed"));
  statusBar()->addWidget(m_statusFileType);

  statusBar()->showMessage(tr("Ready"));
}

/**
 * @brief Read settings from config file (replaces jwp_config.read())
 */
void MainWindow::readSettings() {
  QSettings settings("JWPce", "JWPQt");

  // Restore window geometry
  restoreGeometry(settings.value("geometry").toByteArray());
  restoreState(settings.value("windowState").toByteArray());

  if (m_kanjiBar) {
    ui->actionViewKanjiBar->setChecked(m_kanjiBar->isVisible());
  }

  // Apply saved editor font & undo limit
  applyOptions(false);

  // Apply startup input mode and sync status bar + Mode menu
  int defaultMode = settings.value("editor/defaultInputMode",
                                   JapaneseTextEdit::MODE_ASCII).toInt();
  JapaneseTextEdit::InputMode mode =
      static_cast<JapaneseTextEdit::InputMode>(defaultMode);
  m_textEdit->setInputMode(mode);
  m_statusMode->setText(m_textEdit->inputModeName());
  if (mode == JapaneseTextEdit::MODE_KANJI) {
    ui->actionModeKanji->setChecked(true);
  } else if (mode == JapaneseTextEdit::MODE_JASCII) {
    ui->actionModeJASCII->setChecked(true);
  } else {
    ui->actionModeASCII->setChecked(true);
  }

  // Load recent files list
  m_recentFiles = settings.value("file/recentFiles").toStringList();
  updateRecentFilesMenu();
  updateWindowTitle();
  updateStatusPosition();
}

void MainWindow::applyOptions(bool reloadDictionaries) {
  QSettings settings("JWPce", "JWPQt");

  // Editor font
  QString fontFamily = settings.value("editor/fontFamily", "Monospace").toString();
  int fontSize = qBound(8, settings.value("editor/fontSize", 12).toInt(), 48);
  QFont editorFont(fontFamily, fontSize);
  m_textEdit->setTextFont(editorFont);

  // Undo limit
  int undoLimit = qBound(10, settings.value("editor/undoLimit", 100).toInt(), 1000);
  m_textEdit->setUndoLimit(undoLimit);

  // Dictionary lookup defaults
  if (m_dictLookup) {
    m_dictLookup->applySettings();
  }

  if (reloadDictionaries) {
    loadDictionary();

    // Reload kanjinfo.dat if KanjiInfo panel is open
    if (m_kanjiInfo) {
      QString datPath = FileManager::findKanjiInfoPath();
      if (!datPath.isEmpty()) {
        m_kanjiInfo->loadInfoFile(datPath);
      }
    }
  }
}

/**
 * @brief Write settings to config file (replaces jwp_config.write())
 */
void MainWindow::writeSettings() {
  QSettings settings("JWPce", "JWPQt");

  // Save window geometry and recent files
  settings.setValue("geometry", saveGeometry());
  settings.setValue("windowState", saveState());
  settings.setValue("file/recentFiles", m_recentFiles);
}

bool MainWindow::maybeSave() {
  if (!m_textEdit || !m_textEdit->isModified()) {
    return true;
  }

  QMessageBox::StandardButton ret = QMessageBox::warning(
      this, tr("JWPce"),
      tr("The document has been modified.\nDo you want to save your changes?"),
      QMessageBox::Save | QMessageBox::Discard | QMessageBox::Cancel);

  if (ret == QMessageBox::Save) {
    fileSave();
    return !m_textEdit->isModified();
  }
  if (ret == QMessageBox::Cancel) {
    return false;
  }
  return true;
}

void MainWindow::updateWindowTitle() {
  QString docName = m_currentFile.isEmpty()
                        ? tr("Unnamed")
                        : QFileInfo(m_currentFile).fileName();
  setWindowTitle(tr("JWPce - %1[*]").arg(docName));
  setWindowModified(m_textEdit ? m_textEdit->isModified() : false);
}

void MainWindow::updateStatusPosition() {
  if (!m_textEdit || !m_statusPosition) return;
  int line = 1, col = 1;
  m_textEdit->cursorLineColumn(line, col);
  m_statusPosition->setText(tr("Line %1, Col %2").arg(line).arg(col));
}

void MainWindow::addRecentFile(const QString &path) {
  QString abs = QFileInfo(path).absoluteFilePath();
  if (abs.isEmpty()) return;

  m_recentFiles.removeAll(abs);
  m_recentFiles.prepend(abs);
  while (m_recentFiles.size() > MAX_RECENT_FILES) {
    m_recentFiles.removeLast();
  }

  QSettings settings("JWPce", "JWPQt");
  settings.setValue("file/recentFiles", m_recentFiles);
  updateRecentFilesMenu();
}

void MainWindow::updateRecentFilesMenu() {
  if (!m_recentFilesMenu) return;
  m_recentFilesMenu->clear();

  if (m_recentFiles.isEmpty()) {
    QAction *emptyAct = m_recentFilesMenu->addAction(tr("(No recent files)"));
    emptyAct->setEnabled(false);
    return;
  }

  for (int i = 0; i < m_recentFiles.size(); ++i) {
    const QString &path = m_recentFiles[i];
    QString label = QString("&%1 %2").arg(i + 1).arg(QFileInfo(path).fileName());
    QAction *act = m_recentFilesMenu->addAction(label);
    act->setStatusTip(path);
    act->setToolTip(path);
    connect(act, &QAction::triggered, this, [this, path]() {
      if (maybeSave()) {
        openFile(path);
      }
    });
  }

  m_recentFilesMenu->addSeparator();
  QAction *clearAct = m_recentFilesMenu->addAction(tr("Clear Recent Files"));
  connect(clearAct, &QAction::triggered, this, [this]() {
    m_recentFiles.clear();
    QSettings settings("JWPce", "JWPQt");
    settings.remove("file/recentFiles");
    updateRecentFilesMenu();
  });
}

void MainWindow::renderDocumentForPrint(QPrinter *printer) {
  if (!printer || !m_textEdit) return;
  QTextDocument doc;
  doc.setDefaultFont(m_textEdit->textFont());
  doc.setPlainText(m_textEdit->toPlainText());
  doc.print(printer);
}

// ========== File Menu Slots ==========

void MainWindow::fileNew() {
  if (!maybeSave()) {
    return;
  }
  m_textEdit->clear();
  m_currentFile.clear();
  m_currentFileType = FileManager::FILETYPE_UNNAMED;
  m_statusFileType->setText(FileManager::fileTypeName(m_currentFileType));
  updateWindowTitle();
  updateStatusPosition();
  statusBar()->showMessage(tr("New file created"), 2000);
}

void MainWindow::fileOpen() {
  if (!maybeSave()) {
    return;
  }

  QString fileName =
      QFileDialog::getOpenFileName(this, tr("Open File"), QString(),
                                   tr("JWP Files (*.jwp *.jce);;Text Files "
                                      "(*.txt);;UTF-8 (*.txt);;All Files (*)"));

  if (fileName.isEmpty()) {
    return;
  }

  openFile(fileName);
}

void MainWindow::fileSave() {
  if (m_currentFile.isEmpty()) {
    fileSaveAs();
    return;
  }

  QString content = m_textEdit->toPlainText();

  if (m_fileManager.saveFile(m_currentFile, content, m_currentFileType)) {
    m_textEdit->setModified(false);
    updateWindowTitle();
    statusBar()->showMessage(tr("File saved: %1").arg(m_currentFile), 3000);
  } else {
    QMessageBox::warning(this, tr("Error"),
                         tr("Could not save file: %1").arg(m_currentFile));
  }
}

void MainWindow::fileSaveAs() {
  QSettings settings("JWPce", "JWPQt");
  FileManager::FileType defaultSave = static_cast<FileManager::FileType>(
      settings.value("file/defaultSaveType", FileManager::FILETYPE_UTF8).toInt());

  const QString filterUtf8 = tr("UTF-8 Text (*.txt)");
  const QString filterJwp = tr("JWP Format (*.jwp)");
  const QString filterSjis = tr("Shift-JIS (*.txt)");
  const QString filterEuc = tr("EUC-JP (*.txt)");
  const QString filterAll = tr("All Files (*)");

  QString selectedFilter = filterUtf8;
  if (defaultSave == FileManager::FILETYPE_JWP) selectedFilter = filterJwp;
  else if (defaultSave == FileManager::FILETYPE_SJS) selectedFilter = filterSjis;
  else if (defaultSave == FileManager::FILETYPE_EUC) selectedFilter = filterEuc;

  QString allFilters = QStringList({filterUtf8, filterJwp, filterSjis, filterEuc, filterAll}).join(";;");

  QString fileName = QFileDialog::getSaveFileName(
      this, tr("Save File"), QString(), allFilters, &selectedFilter);

  if (fileName.isEmpty()) {
    return;
  }

  // Determine file type from extension or chosen filter
  FileManager::FileType saveType = defaultSave;
  if (fileName.endsWith(".jwp", Qt::CaseInsensitive) || selectedFilter == filterJwp) {
    saveType = FileManager::FILETYPE_JWP;
  } else if (selectedFilter == filterSjis) {
    saveType = FileManager::FILETYPE_SJS;
  } else if (selectedFilter == filterEuc) {
    saveType = FileManager::FILETYPE_EUC;
  } else if (selectedFilter == filterUtf8) {
    saveType = FileManager::FILETYPE_UTF8;
  }

  QString content = m_textEdit->toPlainText();

  if (m_fileManager.saveFile(fileName, content, saveType)) {
    m_currentFile = fileName;
    m_currentFileType = saveType;
    m_textEdit->setModified(false);
    updateWindowTitle();
    addRecentFile(fileName);
    m_statusFileType->setText(FileManager::fileTypeName(saveType));
    statusBar()->showMessage(tr("File saved as: %1").arg(fileName), 3000);
  } else {
    QMessageBox::warning(this, tr("Error"),
                         tr("Could not save file: %1").arg(fileName));
  }
}

void MainWindow::filePrint() {
  QPrinter printer(QPrinter::HighResolution);
  QPrintDialog dlg(&printer, this);
  dlg.setWindowTitle(tr("Print Document"));
  if (dlg.exec() == QDialog::Accepted) {
    renderDocumentForPrint(&printer);
    statusBar()->showMessage(tr("Document sent to printer"), 3000);
  }
}

void MainWindow::filePrintPreview() {
  QPrinter printer(QPrinter::HighResolution);
  QPrintPreviewDialog preview(&printer, this);
  preview.setWindowTitle(tr("Print Preview"));
  connect(&preview, &QPrintPreviewDialog::paintRequested,
          this, &MainWindow::renderDocumentForPrint);
  preview.exec();
}

void MainWindow::fileClose() {
  if (!maybeSave()) {
    return;
  }
  m_textEdit->clear();
  m_currentFile.clear();
  m_currentFileType = FileManager::FILETYPE_UNNAMED;
  m_statusFileType->setText(FileManager::fileTypeName(m_currentFileType));
  updateWindowTitle();
  updateStatusPosition();
  statusBar()->showMessage(tr("File closed"), 2000);
}

void MainWindow::fileExit() { close(); }

// ========== Edit Menu Slots ==========

void MainWindow::editUndo() {
  m_textEdit->undo();
  updateStatusPosition();
}

void MainWindow::editRedo() {
  m_textEdit->redo();
  updateStatusPosition();
}

void MainWindow::editCut() { m_textEdit->cut(); }

void MainWindow::editCopy() { m_textEdit->copy(); }

void MainWindow::editPaste() { m_textEdit->paste(); }

void MainWindow::editSelectAll() { m_textEdit->selectAll(); }

void MainWindow::editFind() {
  if (!m_findReplaceDialog) {
    m_findReplaceDialog = new FindReplaceDialog(this);
    connect(m_findReplaceDialog, &FindReplaceDialog::findRequested,
            this, [this](const QString &text, bool cs, bool wrap) {
      if (!m_textEdit->findNext(text, cs, wrap)) {
        statusBar()->showMessage(tr("Not found: %1").arg(text), 3000);
      }
    });
    connect(m_findReplaceDialog, &FindReplaceDialog::replaceRequested,
            this, [this](const QString &find, const QString &replace, bool cs) {
      m_textEdit->replaceNext(find, replace, cs);
    });
    connect(m_findReplaceDialog, &FindReplaceDialog::replaceAllRequested,
            this, [this](const QString &find, const QString &replace, bool cs) {
      int count = m_textEdit->replaceAll(find, replace, cs);
      statusBar()->showMessage(
          tr("Replaced %1 occurrence(s)").arg(count), 3000);
    });
  }
  m_findReplaceDialog->showFind();
}

void MainWindow::editReplace() {
  if (!m_findReplaceDialog) {
    // Trigger editFind to create dialog with all connections
    editFind();
  }
  m_findReplaceDialog->showReplace();
}

void MainWindow::editConvertToHiragana() {
  m_textEdit->convertSelection(JapaneseTextEdit::CONVERT_HIRAGANA);
  statusBar()->showMessage(tr("Converted to Hiragana"), 2000);
}

void MainWindow::editConvertToKatakana() {
  m_textEdit->convertSelection(JapaneseTextEdit::CONVERT_KATAKANA);
  statusBar()->showMessage(tr("Converted to Katakana"), 2000);
}

void MainWindow::editConvertToFullWidth() {
  m_textEdit->convertSelection(JapaneseTextEdit::CONVERT_FULLWIDTH);
  statusBar()->showMessage(tr("Converted to Full-Width"), 2000);
}

void MainWindow::editConvertToHalfWidth() {
  m_textEdit->convertSelection(JapaneseTextEdit::CONVERT_HALFWIDTH);
  statusBar()->showMessage(tr("Converted to Half-Width"), 2000);
}

// ========== View Menu Slots ==========

void MainWindow::viewToolbar() {
  bool visible = ui->actionViewToolbar->isChecked();
  ui->fileToolBar->setVisible(visible);
  ui->editToolBar->setVisible(visible);
  ui->toolsToolBar->setVisible(visible);
}

void MainWindow::viewStatusBar() {
  statusBar()->setVisible(ui->actionViewStatusBar->isChecked());
}

void MainWindow::viewKanjiBar() {
  if (m_kanjiBar) {
    m_kanjiBar->setVisible(ui->actionViewKanjiBar->isChecked());
  }
}

// ========== Mode Menu Slots ==========

void MainWindow::setModeKanji() {
  m_textEdit->setInputMode(JapaneseTextEdit::MODE_KANJI);
  statusBar()->showMessage(tr("Switched to Kanji mode"), 2000);
}

void MainWindow::setModeASCII() {
  m_textEdit->setInputMode(JapaneseTextEdit::MODE_ASCII);
  statusBar()->showMessage(tr("Switched to ASCII mode"), 2000);
}

void MainWindow::setModeJASCII() {
  m_textEdit->setInputMode(JapaneseTextEdit::MODE_JASCII);
  statusBar()->showMessage(tr("Switched to JASCII mode"), 2000);
}

// ========== Tools Menu Slots ==========

void MainWindow::toolsDictionary() {
  if (!m_dictLookup) {
    m_dictLookup = new DictionaryLookup(this);
    m_dictLookup->setObjectName("DictionaryLookupDock");
    addDockWidget(Qt::BottomDockWidgetArea, m_dictLookup);

    // Pass the currently-loaded dictionaries
    if (m_edictDict) {
      m_dictLookup->setDictionary(m_edictDict);
    }
    if (m_enamdictDict) {
      m_dictLookup->setNameDictionary(m_enamdictDict);
    }
    QVector<DictionaryLookup::ExtraDictionary> extras;
    for (const LoadedCustomDict &c : m_customDicts) {
      if (c.dict) {
        extras.append({c.name, c.dict});
      }
    }
    m_dictLookup->setExtraDictionaries(extras);

    // Connect double-click insertion
    connect(m_dictLookup, &DictionaryLookup::insertRequested,
            this, [this](const QString &text) {
      m_textEdit->setFocus();
      QKeyEvent *ev = new QKeyEvent(QEvent::KeyPress, 0, Qt::NoModifier, text);
      QApplication::postEvent(m_textEdit, ev);
      if (m_kanjiBar) {
        m_kanjiBar->addRecentKanji(text);
      }
    });
  }

  m_dictLookup->show();
  m_dictLookup->raise();
  statusBar()->showMessage(tr("Dictionary Lookup opened"), 2000);
}

void MainWindow::toolsLookupSelection() {
  QString query = m_textEdit ? m_textEdit->lookupTextAtCursor() : QString();
  toolsDictionary();
  if (m_dictLookup && !query.isEmpty()) {
    m_dictLookup->setSearchText(query);
    statusBar()->showMessage(tr("Dictionary lookup: %1").arg(query), 2000);
  }
}

void MainWindow::toolsKanjiInfo() {
  if (!m_kanjiInfo) {
    m_kanjiInfo = new KanjiInfo(this);
    m_kanjiInfo->setObjectName("KanjiInfoDock");
    addDockWidget(Qt::RightDockWidgetArea, m_kanjiInfo);

    // Load kanjinfo.dat from standard search paths
    QString datPath = FileManager::findKanjiInfoPath();
    if (!datPath.isEmpty()) {
      if (m_kanjiInfo->loadInfoFile(datPath)) {
        qDebug() << "Loaded kanjinfo.dat from" << datPath;
      }
    }

    // Connect cursor position to kanji info updates
    connect(m_textEdit, &JapaneseTextEdit::cursorPositionChanged,
            this, [this]() {
      Position pos = m_textEdit->cursorPosition();
      if (pos.isValid() && pos.paragraph() && pos.position() > 0) {
        ushort ch = pos.paragraph()->charAt(pos.position() - 1);
        KanjiDictionary *dict = m_edictDict ? (KanjiDictionary*)m_edictDict : nullptr;
        m_kanjiInfo->showKanji(QChar(ch), dict);
        // Also update the More Info dialog if it exists and is visible
        if (m_moreInfoDialog && m_moreInfoDialog->isVisible()) {
          KanjiInfoData *infoData = m_kanjiInfo->infoData();
          if (infoData && infoData->isLoaded()) {
            KanjiInfoRecord rec = infoData->getInfo(QChar(ch), INFO_ALL);
            if (rec.valid) {
              m_moreInfoDialog->setRecord(rec, infoData);
            } else {
              m_moreInfoDialog->clearRecord();
            }
          }
        }
      }
    });

    // Connect double-click on kanji/reading → insert into editor
    connect(m_kanjiInfo, &KanjiInfo::insertKanjiRequested,
            this, [this](const QString &text) {
      if (m_textEdit && !text.isEmpty()) {
        m_textEdit->insertTextAtCursor(text);
        if (m_kanjiBar) {
          m_kanjiBar->addRecentKanji(text);
        }
      }
    });
  }
  m_kanjiInfo->show();
  m_kanjiInfo->raise();

  // Show the character at the current cursor position immediately
  Position pos = m_textEdit->cursorPosition();
  if (pos.isValid() && pos.paragraph() && pos.position() > 0) {
    ushort ch = pos.paragraph()->charAt(pos.position() - 1);
    KanjiDictionary *dict = m_edictDict ? (KanjiDictionary*)m_edictDict : nullptr;
    m_kanjiInfo->showKanji(QChar(ch), dict);
  }

  statusBar()->showMessage(tr("Kanji Info panel opened"), 2000);
}

void MainWindow::toolsMoreInfo() {
  // Ensure KanjiInfo panel exists (it owns the KanjiInfoData)
  if (!m_kanjiInfo) {
    toolsKanjiInfo();
  }

  if (!m_moreInfoDialog) {
    m_moreInfoDialog = new MoreInfoDialog(this);

    // Connect the KanjiInfo "More Info…" button to show this dialog
    connect(m_kanjiInfo, &KanjiInfo::moreInfoRequested,
            this, &MainWindow::toolsMoreInfo);
  }
  m_moreInfoDialog->show();
  m_moreInfoDialog->raise();
  m_moreInfoDialog->activateWindow();

  // Show the character at the current cursor position immediately
  Position pos = m_textEdit->cursorPosition();
  if (pos.isValid() && pos.paragraph() && pos.position() > 0) {
    ushort ch = pos.paragraph()->charAt(pos.position() - 1);
    KanjiInfoData *infoData = m_kanjiInfo->infoData();
    if (infoData && infoData->isLoaded()) {
      KanjiInfoRecord rec = infoData->getInfo(QChar(ch), INFO_ALL);
      if (rec.valid) {
        m_moreInfoDialog->setRecord(rec, infoData);
      } else {
        m_moreInfoDialog->clearRecord();
      }
    }
  }

  statusBar()->showMessage(tr("More Info dialog opened"), 2000);
}

void MainWindow::toolsRadicalLookup() {
  // Ensure KanjiInfo panel exists (it owns the KanjiInfoData)
  if (!m_kanjiInfo) {
    toolsKanjiInfo();
  }

  KanjiInfoData *infoData = m_kanjiInfo ? m_kanjiInfo->infoData() : nullptr;
  if (!infoData || !infoData->isLoaded()) {
    QMessageBox::warning(this, tr("Radical Lookup"),
                         tr("kanjinfo.dat is not loaded. Radical Lookup requires the kanji database."));
    return;
  }

  if (!m_radicalLookup) {
    m_radicalLookup = new RadicalLookup(infoData, this);
    connect(m_radicalLookup, &RadicalLookup::kanjiSelected,
            this, [this](QChar ch) {
      if (m_textEdit) {
        m_textEdit->setFocus();
        m_textEdit->insertTextAtCursor(QString(ch));
        if (m_kanjiBar) {
          m_kanjiBar->addRecentKanji(QString(ch));
        }
      }
    });
  }

  m_radicalLookup->show();
  m_radicalLookup->raise();
  m_radicalLookup->activateWindow();
  statusBar()->showMessage(tr("Radical Lookup opened"), 2000);
}

void MainWindow::toolsJISTable() {
  if (!m_jisTable) {
    m_jisTable = new JISTable(this);
    connect(m_jisTable, &JISTable::characterSelected,
            this, [this](QChar ch) {
      // Insert the selected character into the text editor
      m_textEdit->setFocus();
      // Use insertText indirectly via a keyboard simulation approach
      // We call the public API via a Qt event
      QKeyEvent *ev = new QKeyEvent(QEvent::KeyPress, 0, Qt::NoModifier,
                                    QString(ch));
      QApplication::postEvent(m_textEdit, ev);
      if (m_kanjiBar) {
        m_kanjiBar->addRecentKanji(QString(ch));
      }
    });
  }
  m_jisTable->show();
  m_jisTable->raise();
  m_jisTable->activateWindow();
}

void MainWindow::toolsCountKanji() {
  // Get the document text
  QString text = m_textEdit->toPlainText();
  if (text.isEmpty()) {
    QMessageBox::information(this, tr("Kanji Count"),
                             tr("The document is empty."));
    return;
  }

  // Get kanjinfo data from the kanji info panel (if loaded)
  KanjiInfoData *infoData = nullptr;
  if (m_kanjiInfo) {
    infoData = m_kanjiInfo->infoData();
  }

  // Show the count dialog
  KanjiCountDialog dlg(text, infoData, this);
  dlg.exec();
}

void MainWindow::toolsOptions() {
  OptionsDialog::DictStatusInfo statusInfo;
  statusInfo.edictEntries = m_edictDict ? m_edictDict->entryCount() : 0;
  statusInfo.enamdictEntries = m_enamdictDict ? m_enamdictDict->entryCount() : 0;
  statusInfo.wnnLoaded = (m_wnnDict != nullptr);
  statusInfo.kanjiInfoLoaded =
      (m_kanjiInfo && m_kanjiInfo->infoData() && m_kanjiInfo->infoData()->isLoaded());

  OptionsDialog dlg(statusInfo, this);
  bool languageUpdated = false;
  connect(&dlg, &OptionsDialog::settingsApplied,
          this, &MainWindow::applyOptions);
  connect(&dlg, &OptionsDialog::languageChanged, this, [&languageUpdated]() {
    languageUpdated = true;
  });
  connect(&dlg, &OptionsDialog::clearRecentKanjiRequested, this, [this]() {
    if (m_kanjiBar) {
      m_kanjiBar->clearRecent();
    }
  });
  connect(&dlg, &OptionsDialog::reloadDictionariesRequested, this, [this]() {
    applyOptions(true);
  });
  connect(&dlg, &OptionsDialog::manageDictionariesRequested,
          this, &MainWindow::toolsDictionaries);

  if (dlg.exec() == QDialog::Accepted) {
    statusBar()->showMessage(tr("Options saved"), 2000);
  }

  if (languageUpdated) {
    QMessageBox::StandardButton ans = QMessageBox::question(
        this, tr("Language Changed"),
        tr("The interface language has been updated.\n"
           "Do you want to restart JWPce now to apply it to all menus and panels?"),
        QMessageBox::Yes | QMessageBox::No, QMessageBox::Yes);
    if (ans == QMessageBox::Yes && maybeSave()) {
      writeSettings();
      QProcess::startDetached(QCoreApplication::applicationFilePath(),
                              QCoreApplication::arguments().mid(1));
      QCoreApplication::quit();
    }
  }
}

// ========== Help Menu Slots ==========

void MainWindow::helpAbout() {
  QMessageBox::about(
      this, tr("About JWPce"),
      tr("<h2>JWPce 1.67 Qt6</h2>"
         "<p>Japanese Word Processor</p>"
         "<p>Qt6 Migration of the original JWPce</p>"
         "<p>Copyright &copy; Glenn Rosenthal, 1998-2005</p>"
         "<p>Free software under the GNU General Public License</p>"));
}

// ========== Dictionary Slots ==========

/**
 * @brief Load EDICT dictionary from the standard search path on startup
 */
void MainWindow::toolsDictionaries() {
  QVector<DictionaryConfigEntry> entries = DictionariesDialog::loadConfig();

  for (DictionaryConfigEntry &e : entries) {
    if (e.kind == DictionaryConfigEntry::KIND_EDICT) {
      e.loaded = (m_edictDict != nullptr);
      e.entryCount = m_edictDict ? m_edictDict->entryCount() : 0;
      e.resolvedPath = m_edictLoadedPath;
    } else if (e.kind == DictionaryConfigEntry::KIND_NAMES) {
      e.loaded = (m_enamdictDict != nullptr);
      e.entryCount = m_enamdictDict ? m_enamdictDict->entryCount() : 0;
      e.resolvedPath = m_enamdictLoadedPath;
    } else if (e.kind == DictionaryConfigEntry::KIND_WNN) {
      e.loaded = (m_wnnDict != nullptr);
      e.resolvedPath = m_wnnLoadedPath;
    } else if (e.kind == DictionaryConfigEntry::KIND_CUSTOM) {
      for (const LoadedCustomDict &c : m_customDicts) {
        if (c.path == e.path && c.dict) {
          e.loaded = true;
          e.entryCount = c.dict->entryCount();
          e.resolvedPath = c.path;
          break;
        }
      }
    }
  }

  DictionariesDialog dlg(entries, this);
  connect(&dlg, &DictionariesDialog::dictionariesUpdated,
          this, &MainWindow::loadDictionary);
  dlg.exec();
}

void MainWindow::loadDictionary() {
  // Detach and clean up any previously loaded dictionaries before reloading
  m_textEdit->setDictionary(nullptr);
  if (m_dictLookup) {
    m_dictLookup->setDictionary(nullptr);
    m_dictLookup->setNameDictionary(nullptr);
    m_dictLookup->setExtraDictionaries({});
  }
  delete m_wnnDict;
  m_wnnDict = nullptr;
  delete m_edictDict;
  m_edictDict = nullptr;
  delete m_enamdictDict;
  m_enamdictDict = nullptr;
  for (const LoadedCustomDict &c : m_customDicts) {
    delete c.dict;
  }
  m_customDicts.clear();
  m_wnnLoadedPath.clear();
  m_edictLoadedPath.clear();
  m_enamdictLoadedPath.clear();

  const QVector<DictionaryConfigEntry> config = DictionariesDialog::loadConfig();
  bool edictEnabled = true;
  bool enamdictEnabled = true;
  bool wnnEnabled = true;
  for (const DictionaryConfigEntry &e : config) {
    if (e.kind == DictionaryConfigEntry::KIND_EDICT) edictEnabled = e.enabled;
    else if (e.kind == DictionaryConfigEntry::KIND_NAMES) enamdictEnabled = e.enabled;
    else if (e.kind == DictionaryConfigEntry::KIND_WNN) wnnEnabled = e.enabled;
  }

  // --- Load WNN dictionary for kana-to-kanji conversion ---
  if (wnnEnabled) {
    QString wnnDatPath, wnnDixPath;
    if (FileManager::findWnnPaths(wnnDatPath, wnnDixPath)) {
      statusBar()->showMessage(tr("Loading WNN dictionary..."));
      QApplication::processEvents();

      m_wnnDict = new WnnDictionary();
      if (m_wnnDict->loadFromFiles(wnnDatPath, wnnDixPath)) {
        m_wnnLoadedPath = wnnDatPath;
        m_textEdit->setDictionary(m_wnnDict);
        statusBar()->showMessage(
            tr("WNN dictionary loaded for kana-kanji conversion"), 3000);
      } else {
        qDebug() << "WNN dictionary failed to load, will try EDICT";
        delete m_wnnDict;
        m_wnnDict = nullptr;
      }
    } else {
      qDebug() << "WNN dictionary files not found in standard locations";
    }
  }

  // --- Load EDICT ---
  if (edictEnabled) {
    QString dictPath = FileManager::findDictionaryPath();
    if (dictPath.isEmpty()) {
      statusBar()->showMessage(
          tr("EDICT not found — using built-in dictionary (%1 words)").arg(0), 5000);
    } else {
      m_edictDict = new EdictDictionary();
      statusBar()->showMessage(tr("Loading dictionary: %1").arg(dictPath));
      QApplication::processEvents();

      if (m_edictDict->loadFromFile(dictPath)) {
        m_edictLoadedPath = dictPath;
        if (!m_wnnDict) {
          m_textEdit->setDictionary(m_edictDict);
        }
        if (m_dictLookup) {
          m_dictLookup->setDictionary(m_edictDict);
        }
        statusBar()->showMessage(
            tr("Dictionary loaded: %1 entries").arg(m_edictDict->entryCount()), 5000);
      } else {
        statusBar()->showMessage(
            tr("Failed to load dictionary: %1").arg(dictPath), 5000);
        delete m_edictDict;
        m_edictDict = nullptr;
      }
    }
  }

  // --- Load ENAMDICT (names) ---
  if (enamdictEnabled) {
    QString nameDictPath = FileManager::findNameDictionaryPath();
    if (!nameDictPath.isEmpty()) {
      m_enamdictDict = new EdictDictionary();
      statusBar()->showMessage(tr("Loading names dictionary: %1").arg(nameDictPath));
      QApplication::processEvents();

      if (m_enamdictDict->loadFromFile(nameDictPath)) {
        m_enamdictLoadedPath = nameDictPath;
        if (m_dictLookup) {
          m_dictLookup->setNameDictionary(m_enamdictDict);
        }
        statusBar()->showMessage(
            tr("Dictionaries loaded: EDICT %1, ENAMDICT %2 entries")
                .arg(m_edictDict ? m_edictDict->entryCount() : 0)
                .arg(m_enamdictDict->entryCount()), 5000);
      } else {
        qDebug() << "Failed to load ENAMDICT:" << nameDictPath;
        delete m_enamdictDict;
        m_enamdictDict = nullptr;
      }
    }
  }

  // --- Load enabled custom dictionaries ---
  QVector<DictionaryLookup::ExtraDictionary> extras;
  for (const DictionaryConfigEntry &e : config) {
    if (e.kind != DictionaryConfigEntry::KIND_CUSTOM || !e.enabled) continue;
    EdictDictionary *custom = new EdictDictionary();
    if (custom->loadFromFile(e.path)) {
      m_customDicts.append({e.name, e.path, custom});
      extras.append({e.name, custom});
      if (!m_wnnDict && !m_edictDict) {
        m_textEdit->setDictionary(custom);
      }
    } else {
      qDebug() << "Failed to load custom dictionary:" << e.path;
      delete custom;
    }
  }

  if (m_dictLookup) {
    m_dictLookup->setExtraDictionaries(extras);
  }
}

/**
 * @brief Let user pick a dictionary file manually
 */
void MainWindow::loadDictionaryFromFile() {
  QString startDir = QCoreApplication::applicationDirPath();
  QString fileName = QFileDialog::getOpenFileName(
      this, tr("Open Dictionary File"), startDir,
      tr("EDICT Files (edict edict2 enamdict *.dict *.dic *.txt);;All Files (*)"));

  if (fileName.isEmpty()) {
    return;
  }

  if (!m_edictDict) {
    m_edictDict = new EdictDictionary();
  }

  statusBar()->showMessage(tr("Loading dictionary: %1").arg(fileName));
  QApplication::processEvents();

  if (m_edictDict->loadFromFile(fileName)) {
    if (!m_wnnDict) {
      m_textEdit->setDictionary(m_edictDict);
    }
    if (m_dictLookup) {
      m_dictLookup->setDictionary(m_edictDict);
    }

    // Persist chosen dictionary path & folder for future launches
    QSettings settings("JWPce", "JWPQt");
    settings.setValue("dict/edictEnabled", true);
    settings.setValue("paths/edict", fileName);
    settings.setValue("paths/dictDir", QFileInfo(fileName).absolutePath());
    m_edictLoadedPath = fileName;

    // Also try loading ENAMDICT from the newly configured folder if not yet loaded
    if (!m_enamdictDict) {
      QString nameDictPath = FileManager::findNameDictionaryPath();
      if (!nameDictPath.isEmpty()) {
        m_enamdictDict = new EdictDictionary();
        if (m_enamdictDict->loadFromFile(nameDictPath)) {
          if (m_dictLookup) {
            m_dictLookup->setNameDictionary(m_enamdictDict);
          }
        } else {
          delete m_enamdictDict;
          m_enamdictDict = nullptr;
        }
      }
    }

    statusBar()->showMessage(
        tr("Dictionary loaded: %1 entries").arg(m_edictDict->entryCount()), 5000);
  } else {
    QMessageBox::warning(this, tr("Dictionary Error"),
                         tr("Could not load dictionary file:\n%1").arg(fileName));
    statusBar()->showMessage(tr("Dictionary load failed"), 3000);
  }
}

// ========== Public API ==========

/**
 * @brief Open a file by path — used for command-line arguments
 */
void MainWindow::openFile(const QString &path) {
  QFileInfo info(path);
  if (!info.exists()) {
    statusBar()->showMessage(tr("File not found: %1").arg(path), 5000);
    return;
  }

  QString absPath = info.absoluteFilePath();
  QString content;
  FileManager::FileType fileType;

  if (m_fileManager.loadFile(absPath, content, fileType)) {
    m_textEdit->setPlainText(content);
    m_currentFile = absPath;
    m_currentFileType = fileType;
    updateWindowTitle();
    addRecentFile(absPath);
    m_statusFileType->setText(FileManager::fileTypeName(fileType));
    updateStatusPosition();
    statusBar()->showMessage(tr("File loaded: %1").arg(absPath), 3000);
  } else {
    statusBar()->showMessage(
        tr("Could not open file: %1").arg(absPath), 5000);
  }
}
