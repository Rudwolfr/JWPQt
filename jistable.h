//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - JIS Character Table Dialog                     //
//                                                                   //
//  A dialog for browsing and inserting Japanese characters         //
//  from the JIS X 0208 / Unicode character set.                    //
//                                                                   //
//===================================================================//

#ifndef JISTABLE_H
#define JISTABLE_H

#include <QDialog>
#include <QTableWidget>
#include <QLineEdit>
#include <QLabel>

/**
 * @brief JIS Character Table dialog
 *
 * Displays a grid of Japanese characters that users can click
 * to inspect or double-click to insert into the document.
 *
 * Coverage:
 *   - Hiragana      (U+3041–U+3096)
 *   - Katakana      (U+30A1–U+30F6)
 *   - CJK Common    (U+4E00–U+9FFF, sampled)
 *   - Kanji Education Level 1-6 subset
 */
class JISTable : public QDialog {
  Q_OBJECT

public:
  explicit JISTable(QWidget *parent = nullptr);
  ~JISTable() override;

signals:
  /**
   * @brief Emitted when user double-clicks a character to insert it
   */
  void characterSelected(QChar ch);

private slots:
  void onCellClicked(int row, int col);
  void onCellDoubleClicked(int row, int col);
  void onSearchTextChanged(const QString &text);
  void insertSelectedChar();

private:
  void setupUI();
  void populateTable();
  void addSection(const QString &title, uint32_t from, uint32_t to);

  QTableWidget *m_table;
  QLineEdit *m_searchEdit;
  QLabel *m_charInfo;
  QLabel *m_codeInfo;

  static const int COLS = 16; // Characters per row
};

#endif // JISTABLE_H
