#ifndef FINDREPLACEDIALOG_H
#define FINDREPLACEDIALOG_H

#include <QDialog>

class QCheckBox;
class QLabel;
class QLineEdit;
class QPushButton;

/**
 * @brief Modeless Find & Replace dialog
 *
 * Provides search field, replace field, and options.
 * Emits signals that MainWindow connects to the editor's search methods.
 */
class FindReplaceDialog : public QDialog {
  Q_OBJECT

public:
  explicit FindReplaceDialog(QWidget *parent = nullptr);

  /// Show in find-only mode (replace field hidden)
  void showFind();
  /// Show in find+replace mode
  void showReplace();

  QString searchText() const;
  QString replaceText() const;
  bool caseSensitive() const;
  bool wrapAround() const;

signals:
  void findRequested(const QString &text, bool caseSensitive, bool wrapAround);
  void replaceRequested(const QString &find, const QString &replace,
                        bool caseSensitive);
  void replaceAllRequested(const QString &find, const QString &replace,
                           bool caseSensitive);

private slots:
  void onFindNext();
  void onReplace();
  void onReplaceAll();

private:
  void setupUi();

  QLineEdit *m_searchField;
  QLineEdit *m_replaceField;
  QLabel *m_replaceLabel;
  QPushButton *m_findNextBtn;
  QPushButton *m_replaceBtn;
  QPushButton *m_replaceAllBtn;
  QPushButton *m_closeBtn;
  QCheckBox *m_caseSensitiveCheck;
  QCheckBox *m_wrapAroundCheck;
};

#endif // FINDREPLACEDIALOG_H
