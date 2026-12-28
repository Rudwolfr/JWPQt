//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Dictionary Lookup Panel                         //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Dockable panel for interactive dictionary search.  Accepts       //
//  Japanese (kanji/kana) or English queries and shows matching      //
//  entries from the EDICT and ENAMDICT dictionaries.                //
//                                                                   //
//===================================================================//

#ifndef DICTIONARYLOOKUP_H
#define DICTIONARYLOOKUP_H

#include "edictdictionary.h"
#include <QDockWidget>
#include <QVector>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QListWidget;
class QPushButton;

/**
 * @brief Dockable dictionary lookup panel
 *
 * Provides a search field where the user can type Japanese text
 * (kanji or kana) or English words to look up in the EDICT dictionary.
 * Optionally searches ENAMDICT (Japanese names) as well.
 * Supports search modes: Contains, Begins With, Ends With, Exact Match.
 *
 * Emits insertRequested() when the user double-clicks an entry so
 * the kanji can be inserted into the editor.
 */
class DictionaryLookup : public QDockWidget {
  Q_OBJECT

public:
  /// Search mode for the dictionary lookup
  enum SearchMode {
    SEARCH_CONTAINS = 0,
    SEARCH_BEGINS_WITH,
    SEARCH_ENDS_WITH,
    SEARCH_EXACT
  };

  /// Custom enabled dictionary descriptor
  struct ExtraDictionary {
    QString name;
    EdictDictionary *dict = nullptr;
  };

  explicit DictionaryLookup(QWidget *parent = nullptr);

  /// Set the main EDICT dictionary used for lookups
  void setDictionary(EdictDictionary *dict);

  /// Set the ENAMDICT names dictionary used for name lookups
  void setNameDictionary(EdictDictionary *dict);

  /// Set additional enabled custom EDICT-format dictionaries
  void setExtraDictionaries(const QVector<ExtraDictionary> &extras);

  /// Pre-fill the search field (e.g. from selected text)
  void setSearchText(const QString &text);

  /// Apply saved preferences (default match mode, names toggle, max results)
  void applySettings();

signals:
  /// Emitted when the user double-clicks an entry to insert its kanji
  void insertRequested(const QString &text);

private slots:
  void performSearch();
  void onItemDoubleClicked();

private:
  void setupUi();

  QLineEdit *m_searchField;
  QPushButton *m_searchBtn;
  QComboBox *m_searchModeCombo;
  QCheckBox *m_namesCheckBox;
  QListWidget *m_resultsList;
  QLabel *m_statusLabel;

  EdictDictionary *m_dict;
  EdictDictionary *m_nameDict;
  QVector<ExtraDictionary> m_extraDicts;
  int m_maxResults;
};

#endif // DICTIONARYLOOKUP_H
