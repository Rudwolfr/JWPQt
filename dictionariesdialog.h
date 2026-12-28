//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Dictionaries Configuration Dialog               //
//                                                                   //
//  Ported in spirit from JWPxp's Dictionaries dialog: allows users  //
//  to enable/disable built-in & external dictionaries (EDICT,       //
//  ENAMDICT, WNN, and custom EDICT-format dictionaries such as      //
//  Japanese-Spanish or specialized glossaries), configure paths,    //
//  and reorder custom search priority.                              //
//                                                                   //
//===================================================================//

#ifndef DICTIONARIESDIALOG_H
#define DICTIONARIESDIALOG_H

#include <QDialog>
#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QString>
#include <QTreeWidget>
#include <QVector>

/**
 * @brief Descriptor for a configurable dictionary entry
 */
struct DictionaryConfigEntry {
  enum Kind {
    KIND_EDICT = 0,   // Main EDICT dictionary
    KIND_NAMES,       // ENAMDICT names dictionary
    KIND_WNN,         // WNN kana-to-kanji conversion dictionary
    KIND_CUSTOM       // User-added EDICT-format dictionary
  };

  QString id;           // "edict", "enamdict", "wnn", or custom id
  QString name;         // Display name
  QString path;         // Configured path (empty = auto-detect for built-ins)
  QString resolvedPath; // Actual path currently resolved/loaded (read-only info)
  Kind kind = KIND_CUSTOM;
  bool enabled = true;
  bool loaded = false;
  int entryCount = 0;
};

/**
 * @brief JWPXP-style Dictionary Manager dialog (Tools -> Dictionaries...)
 *
 * Lets the user check/uncheck dictionaries to enable or disable them,
 * add/remove custom EDICT dictionaries, change file paths, and reorder
 * custom dictionaries.
 */
class DictionariesDialog : public QDialog {
  Q_OBJECT

public:
  explicit DictionariesDialog(const QVector<DictionaryConfigEntry> &entries,
                              QWidget *parent = nullptr);
  ~DictionariesDialog() override;

  /**
   * @brief Load the persisted dictionary configuration merged with runtime status
   */
  static QVector<DictionaryConfigEntry> loadConfig();

  /**
   * @brief Save dictionary enabled states, paths, and custom list to QSettings
   */
  static void saveConfig(const QVector<DictionaryConfigEntry> &entries);

signals:
  /**
   * @brief Emitted when OK or Apply saves updated dictionary settings
   */
  void dictionariesUpdated();

private slots:
  void onItemChanged(QTreeWidgetItem *item, int column);
  void onSelectionChanged();
  void onAddCustom();
  void onRemoveCustom();
  void onBrowsePath();
  void onResetPath();
  void onMoveUp();
  void onMoveDown();
  void onEnableAll();
  void onDisableAll();
  void onAccept();
  void onApply();

private:
  void setupUi();
  void populateTree();
  void updateButtonStates();
  int currentRowIndex() const;

  QVector<DictionaryConfigEntry> m_entries;
  bool m_populating;

  QTreeWidget *m_tree;
  QLabel *m_hintLabel;
  QPushButton *m_addBtn;
  QPushButton *m_removeBtn;
  QPushButton *m_browseBtn;
  QPushButton *m_resetPathBtn;
  QPushButton *m_upBtn;
  QPushButton *m_downBtn;
  QPushButton *m_enableAllBtn;
  QPushButton *m_disableAllBtn;
  QDialogButtonBox *m_buttonBox;
};

#endif // DICTIONARIESDIALOG_H
