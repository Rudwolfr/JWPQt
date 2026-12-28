//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Options / Preferences Dialog                   //
//                                                                   //
//  Provides a tabbed preferences dialog (General, Editor & Font,    //
//  Dictionary, Paths) backed by QSettings("JWPce", "JWPQt").        //
//                                                                   //
//===================================================================//

#ifndef OPTIONSDIALOG_H
#define OPTIONSDIALOG_H

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFontComboBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSpinBox>
#include <QTabWidget>

/**
 * @brief Application preferences dialog (Tools -> Options...)
 *
 * Persists user preferences via QSettings("JWPce", "JWPQt") and emits
 * settingsApplied(bool pathsChanged) on OK / Apply so the main window
 * can update fonts, input defaults, dictionary lookup behavior, and
 * reload dictionaries when paths change.
 */
class OptionsDialog : public QDialog {
  Q_OBJECT

public:
  struct DictStatusInfo {
    int edictEntries = 0;
    int enamdictEntries = 0;
    bool wnnLoaded = false;
    bool kanjiInfoLoaded = false;
  };

  explicit OptionsDialog(const DictStatusInfo &statusInfo,
                         QWidget *parent = nullptr);
  ~OptionsDialog() override;

signals:
  /**
   * @brief Emitted when settings are saved via OK or Apply
   * @param pathsChanged true if any dictionary/data path setting changed
   */
  void settingsApplied(bool pathsChanged);

  /**
   * @brief Emitted when user changes the UI language setting
   */
  void languageChanged();

  /**
   * @brief Emitted when user clicks "Clear Recent Kanji History"
   */
  void clearRecentKanjiRequested();

  /**
   * @brief Emitted when user clicks "Reload Dictionaries Now"
   */
  void reloadDictionariesRequested();

  /**
   * @brief Emitted when user clicks "Manage Dictionaries..."
   */
  void manageDictionariesRequested();

private slots:
  void onAccept();
  void onApply();
  void onRestoreDefaults();
  void updateFontPreview();
  void browseDictDir();
  void browseEdictFile();
  void browseEnamdictFile();
  void browseKanjiInfoFile();

private:
  void setupUi(const DictStatusInfo &statusInfo);
  QWidget *createGeneralTab();
  QWidget *createFontTab();
  QWidget *createDictionaryTab(const DictStatusInfo &statusInfo);
  QWidget *createPathsTab();

  void loadSettings();
  bool saveSettings(); // returns true if paths changed

  QTabWidget *m_tabs;
  QDialogButtonBox *m_buttonBox;

  // --- General Tab ---
  QComboBox *m_languageCombo;
  QComboBox *m_defaultModeCombo;
  QComboBox *m_defaultSaveTypeCombo;
  QCheckBox *m_openKanjiInfoCheck;
  QPushButton *m_clearRecentBtn;

  // --- Font & Editor Tab ---
  QFontComboBox *m_fontCombo;
  QSpinBox *m_fontSizeSpin;
  QLabel *m_fontPreviewLabel;
  QSpinBox *m_undoLimitSpin;

  // --- Dictionary Tab ---
  QComboBox *m_dictMatchModeCombo;
  QCheckBox *m_dictNamesDefaultCheck;
  QSpinBox *m_dictMaxResultsSpin;
  QCheckBox *m_dictAutoLoadCheck;
  QCheckBox *m_enableEdictCheck;
  QCheckBox *m_enableEnamdictCheck;
  QCheckBox *m_enableWnnCheck;
  QLabel *m_dictStatusLabel;
  QPushButton *m_reloadDictsBtn;
  QPushButton *m_manageDictsBtn;

  // --- Paths Tab ---
  QLineEdit *m_dictDirEdit;
  QLineEdit *m_edictPathEdit;
  QLineEdit *m_enamdictPathEdit;
  QLineEdit *m_kanjiInfoPathEdit;

  // Snapshot of initial path settings to detect changes
  QString m_origLanguage;
  QString m_origDictDir;
  QString m_origEdictPath;
  QString m_origEnamdictPath;
  QString m_origKanjiInfoPath;
  bool m_origEdictEnabled;
  bool m_origEnamdictEnabled;
  bool m_origWnnEnabled;
};

#endif // OPTIONSDIALOG_H
