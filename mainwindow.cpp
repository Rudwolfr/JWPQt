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
#include <QMenuBar>
#include <QMessageBox>
#include <QProgressDialog>
#include <QSettings>
#include <QStatusBar>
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
      m_findReplaceDialog(nullptr) {
  // Load UI from mainwindow.ui
  ui->setupUi(this);

  // The central widget is a promoted JapaneseTextEdit in the .ui
  m_textEdit = ui->textEdit;

  // Connect widget signals to status bar updates
  connect(m_textEdit, &JapaneseTextEdit::inputModeChanged, this,
          [this]() { m_statusMode->setText(m_textEdit->inputModeName()); });

  // Connect all .ui actions to slots
  connectActions();

  // Create status bar widgets (not handled by .ui)
  createStatusBar();

  // Load settings
  readSettings();

  // Load EDICT dictionary in background
  QTimer::singleShot(100, this, &MainWindow::loadDictionary);

  // Set initial window size
  resize(800, 600);
}

MainWindow::~MainWindow() {
  delete m_wnnDict;
  delete m_edictDict;
  delete m_enamdictDict;
  delete ui;
}

/**
 * @brief Handle window close event
 *
 * Replaces WM_CLOSE handling in original window procedure
 */
void MainWindow::closeEvent(QCloseEvent *event) {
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
  ui->menuTools->insertSeparator(ui->actionLoadDictionary);
  connect(actionDictLookup, &QAction::triggered,
          this, &MainWindow::toolsDictionary);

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
}

/**
 * @brief Write settings to config file (replaces jwp_config.write())
 */
void MainWindow::writeSettings() {
  QSettings settings("JWPce", "JWPQt");

  // Save window geometry
  settings.setValue("geometry", saveGeometry());
  settings.setValue("windowState", saveState());
}

// ========== File Menu Slots ==========

void MainWindow::fileNew() {
  m_textEdit->clear();
  m_currentFile.clear();
  m_currentFileType = FileManager::FILETYPE_UNNAMED;
  setWindowTitle(tr("JWPce - Unnamed"));
  statusBar()->showMessage(tr("New file created"), 2000);
}

void MainWindow::fileOpen() {
  QString fileName =
      QFileDialog::getOpenFileName(this, tr("Open File"), QString(),
                                   tr("JWP Files (*.jwp *.jce);;Text Files "
                                      "(*.txt);;UTF-8 (*.txt);;All Files (*)"));

  if (fileName.isEmpty()) {
    return;
  }

  QString content;
  FileManager::FileType fileType;

  if (m_fileManager.loadFile(fileName, content, fileType)) {
    m_textEdit->setPlainText(content);
    m_currentFile = fileName;
    m_currentFileType = fileType;

    // Update window title and status
    setWindowTitle(tr("JWPce - %1").arg(QFileInfo(fileName).fileName()));
    m_statusFileType->setText(FileManager::fileTypeName(fileType));
    statusBar()->showMessage(tr("File loaded: %1").arg(fileName), 3000);
  } else {
    QMessageBox::warning(this, tr("Error"),
                         tr("Could not open file: %1").arg(fileName));
  }
}

void MainWindow::fileSave() {
  if (m_currentFile.isEmpty()) {
    fileSaveAs();
    return;
  }

  QString content = m_textEdit->toPlainText();

  if (m_fileManager.saveFile(m_currentFile, content, m_currentFileType)) {
    statusBar()->showMessage(tr("File saved: %1").arg(m_currentFile), 3000);
  } else {
    QMessageBox::warning(this, tr("Error"),
                         tr("Could not save file: %1").arg(m_currentFile));
  }
}

void MainWindow::fileSaveAs() {
  QString fileName = QFileDialog::getSaveFileName(
      this, tr("Save File"), QString(),
      tr("UTF-8 Text (*.txt);;JWP Format (*.jwp);;Shift-JIS (*.txt);;All Files "
         "(*)"));

  if (fileName.isEmpty()) {
    return;
  }

  // Determine file type from extension or filter
  FileManager::FileType saveType = FileManager::FILETYPE_UTF8;
  if (fileName.endsWith(".jwp", Qt::CaseInsensitive)) {
    saveType = FileManager::FILETYPE_JWP;
  }

  QString content = m_textEdit->toPlainText();

  if (m_fileManager.saveFile(fileName, content, saveType)) {
    m_currentFile = fileName;
    m_currentFileType = saveType;
    setWindowTitle(tr("JWPce - %1").arg(QFileInfo(fileName).fileName()));
    m_statusFileType->setText(FileManager::fileTypeName(saveType));
    statusBar()->showMessage(tr("File saved as: %1").arg(fileName), 3000);
  } else {
    QMessageBox::warning(this, tr("Error"),
                         tr("Could not save file: %1").arg(fileName));
  }
}

void MainWindow::fileClose() {
  m_textEdit->clear();
  statusBar()->showMessage(tr("File closed"), 2000);
}

void MainWindow::fileExit() { close(); }

// ========== Edit Menu Slots ==========

void MainWindow::editUndo() { m_textEdit->undo(); }

void MainWindow::editRedo() { m_textEdit->redo(); }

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
  // TODO: Implement kanji bar
  statusBar()->showMessage(tr("Kanji bar not yet implemented"), 2000);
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

    // Connect double-click insertion
    connect(m_dictLookup, &DictionaryLookup::insertRequested,
            this, [this](const QString &text) {
      m_textEdit->setFocus();
      QKeyEvent *ev = new QKeyEvent(QEvent::KeyPress, 0, Qt::NoModifier, text);
      QApplication::postEvent(m_textEdit, ev);
    });
  }

  m_dictLookup->show();
  m_dictLookup->raise();
  statusBar()->showMessage(tr("Dictionary Lookup opened"), 2000);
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
  statusBar()->showMessage(tr("Options not yet implemented"), 2000);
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
void MainWindow::loadDictionary() {
  // --- Load WNN dictionary for kana-to-kanji conversion ---
  QString wnnDatPath, wnnDixPath;
  if (FileManager::findWnnPaths(wnnDatPath, wnnDixPath)) {
    statusBar()->showMessage(tr("Loading WNN dictionary..."));
    QApplication::processEvents();

    m_wnnDict = new WnnDictionary();
    if (m_wnnDict->loadFromFiles(wnnDatPath, wnnDixPath)) {
      // Use WNN as the primary kana-to-kanji conversion dictionary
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

  // --- Load EDICT ---
  QString dictPath = FileManager::findDictionaryPath();
  if (dictPath.isEmpty()) {
    statusBar()->showMessage(
        tr("EDICT not found — using built-in dictionary (%1 words)").arg(0), 5000);
  } else {
    if (!m_edictDict) {
      m_edictDict = new EdictDictionary();
    }

    statusBar()->showMessage(tr("Loading dictionary: %1").arg(dictPath));
    QApplication::processEvents();

    if (m_edictDict->loadFromFile(dictPath)) {
      // Only use EDICT for conversion if WNN is not available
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

  // --- Load ENAMDICT (names) ---
  QString nameDictPath = FileManager::findNameDictionaryPath();
  if (!nameDictPath.isEmpty()) {
    if (!m_enamdictDict) {
      m_enamdictDict = new EdictDictionary();
    }

    statusBar()->showMessage(tr("Loading names dictionary: %1").arg(nameDictPath));
    QApplication::processEvents();

    if (m_enamdictDict->loadFromFile(nameDictPath)) {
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
    settings.setValue("paths/edict", fileName);
    settings.setValue("paths/dictDir", QFileInfo(fileName).absolutePath());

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
    setWindowTitle(tr("JWPce - %1").arg(info.fileName()));
    m_statusFileType->setText(FileManager::fileTypeName(fileType));
    statusBar()->showMessage(tr("File loaded: %1").arg(absPath), 3000);
  } else {
    statusBar()->showMessage(
        tr("Could not open file: %1").arg(absPath), 5000);
  }
}
