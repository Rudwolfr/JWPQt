#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "dictionariesdialog.h"
#include "dictionarylookup.h"
#include "edictdictionary.h"
#include "filemanager.h"
#include "wnndict.h"
#include "findreplacedialog.h"
#include "japanesetextedit.h"
#include "jistable.h"
#include "kanjibar.h"
#include "kanjiinfo.h"
#include "moreinfodialog.h"
#include "optionsdialog.h"
#include "radicallookup.h"
#include <QLabel>
#include <QMainWindow>
#include <QMenu>

class QPrinter;

QT_BEGIN_NAMESPACE
namespace Ui {
class MainWindow;
}
QT_END_NAMESPACE

/**
 * @brief Main window for JWPce Qt6 application
 *
 * This is the Qt6 migration of the original Windows-based JWPce
 * Japanese word processor. Uses mainwindow.ui for layout and
 * action definitions via Qt Designer.
 */
class MainWindow : public QMainWindow {
  Q_OBJECT

public:
  explicit MainWindow(QWidget *parent = nullptr);
  ~MainWindow();

  /// Open a file by path (used for command-line arguments)
  void openFile(const QString &path);

protected:
  void closeEvent(QCloseEvent *event) override;

private slots:
  // File menu actions
  void fileNew();
  void fileOpen();
  void fileSave();
  void fileSaveAs();
  void filePrint();
  void filePrintPreview();
  void fileClose();
  void fileExit();

  // Edit menu actions
  void editUndo();
  void editRedo();
  void editCut();
  void editCopy();
  void editPaste();
  void editSelectAll();
  void editFind();
  void editReplace();
  void editConvertToHiragana();
  void editConvertToKatakana();
  void editConvertToFullWidth();
  void editConvertToHalfWidth();

  // View menu actions
  void viewToolbar();
  void viewStatusBar();
  void viewKanjiBar();

  // Mode menu actions
  void setModeKanji();
  void setModeASCII();
  void setModeJASCII();

  // Tools menu actions
  void toolsDictionary();
  void toolsDictionaries();
  void toolsLookupSelection();
  void toolsKanjiInfo();
  void toolsRadicalLookup();
  void toolsJISTable();
  void toolsMoreInfo();
  void toolsCountKanji();
  void toolsOptions();

  // Help menu actions
  void helpAbout();

  // Dictionary
  void loadDictionary();
  void loadDictionaryFromFile();  // Triggered from menu

private:
  void connectActions();
  void createStatusBar();
  void readSettings();
  void writeSettings();
  void applyOptions(bool reloadDictionaries);
  bool maybeSave();
  void updateWindowTitle();
  void updateStatusPosition();
  void addRecentFile(const QString &path);
  void updateRecentFilesMenu();
  void renderDocumentForPrint(QPrinter *printer);

  // UI from Qt Designer
  Ui::MainWindow *ui;

  // Central widget - text editor for Japanese text
  JapaneseTextEdit *m_textEdit;

  // WNN dictionary for kana-to-kanji conversion (loaded on startup)
  WnnDictionary *m_wnnDict;

  // EDICT dictionary (loaded asynchronously on startup)
  EdictDictionary *m_edictDict;

  // ENAMDICT names dictionary (loaded asynchronously on startup)
  EdictDictionary *m_enamdictDict;

  // Custom enabled EDICT-format dictionaries
  struct LoadedCustomDict {
    QString name;
    QString path;
    EdictDictionary *dict = nullptr;
  };
  QVector<LoadedCustomDict> m_customDicts;

  QString m_wnnLoadedPath;
  QString m_edictLoadedPath;
  QString m_enamdictLoadedPath;

  // Dictionary Lookup dock widget
  DictionaryLookup *m_dictLookup;

  // JIS Table dialog (created on demand)
  JISTable *m_jisTable;

  // Kanji Info dock widget
  KanjiInfo *m_kanjiInfo;

  // More Info dialog (created on demand)
  MoreInfoDialog *m_moreInfoDialog;

  // Radical Lookup dialog (created on demand)
  RadicalLookup *m_radicalLookup;

  // Kanji Bar toolbar
  KanjiBar *m_kanjiBar;

  // Find/Replace dialog (created on demand)
  FindReplaceDialog *m_findReplaceDialog;

  // Status bar widgets
  QLabel *m_statusMode;
  QLabel *m_statusPosition;
  QLabel *m_statusFileType;

  // File management
  FileManager m_fileManager;
  QString m_currentFile;
  FileManager::FileType m_currentFileType;
  QMenu *m_recentFilesMenu;
  QStringList m_recentFiles;
  static const int MAX_RECENT_FILES = 8;
};

#endif // MAINWINDOW_H
