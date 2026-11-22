//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - More Info Dialog                                //
//                                                                   //
//  A modeless dialog that shows a configurable, scrollable list of  //
//  all dictionary reference fields for the current kanji character. //
//  Users can toggle which fields are visible via a configure mode.  //
//  Settings are persisted via QSettings.                            //
//                                                                   //
//  Port of dlg_moreinfo from original JWPce/JWPxp.                 //
//                                                                   //
//===================================================================//

#ifndef MOREINFODIALOG_H
#define MOREINFODIALOG_H

#include "kanjinfodata.h"
#include <QCheckBox>
#include <QDialog>
#include <QLabel>
#include <QPushButton>
#include <QScrollArea>
#include <QSet>
#include <QStackedWidget>
#include <QTableWidget>
#include <QVBoxLayout>

//-------------------------------------------------------------------
//  Descriptor for one dictionary reference field
//-------------------------------------------------------------------
struct InfoFieldDef {
  QString key;          // Internal key for QSettings persistence
  QString label;        // Human-readable label
  int     requiredLevel; // InfoLevel needed to decode this field
};

//-------------------------------------------------------------------
//  Complete catalog of all displayable fields (29 entries)
//-------------------------------------------------------------------
const QVector<InfoFieldDef> &infoFieldCatalog();

//-------------------------------------------------------------------
//  MoreInfoDialog — modeless dialog showing all kanji dict references
//-------------------------------------------------------------------
class MoreInfoDialog : public QDialog {
  Q_OBJECT

public:
  explicit MoreInfoDialog(QWidget *parent = nullptr);
  ~MoreInfoDialog() override;

  /**
   * @brief Update the dialog with a new kanji record
   * @param rec       The kanji info record (should have INFO_ALL loaded)
   * @param infoData  Pointer to the database (for ensureLoaded if needed)
   */
  void setRecord(const KanjiInfoRecord &rec, KanjiInfoData *infoData);

  /**
   * @brief Clear the dialog when no kanji is selected
   */
  void clearRecord();

private slots:
  void switchToConfigure();
  void switchToInfo();
  void onSelectAll();
  void onSelectNone();
  void onShowEmptyToggled(bool checked);

private:
  void setupUI();
  void loadSettings();
  void saveSettings();
  void refreshInfoTable();
  QString fieldValue(const KanjiInfoRecord &rec, const QString &key) const;

  // Current record
  KanjiInfoRecord m_record;
  KanjiInfoData  *m_infoData;

  // Visibility configuration
  QSet<QString>   m_visibleFields;
  bool            m_showEmpty;

  // --- UI ---
  QStackedWidget *m_stack;

  // Info page (page 0)
  QWidget        *m_infoPage;
  QLabel         *m_infoCharLabel;
  QTableWidget   *m_infoTable;
  QPushButton    *m_configureBtn;

  // Configure page (page 1)
  QWidget        *m_configPage;
  QScrollArea    *m_configScroll;
  QWidget        *m_configContainer;
  QVBoxLayout    *m_configLayout;
  QVector<QCheckBox *> m_fieldCheckboxes;
  QCheckBox      *m_showEmptyCheckbox;
  QPushButton    *m_allOnBtn;
  QPushButton    *m_allOffBtn;
  QPushButton    *m_doneBtn;
};

#endif // MOREINFODIALOG_H
