#include "findreplacedialog.h"
#include <QCheckBox>
#include <QGridLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>

FindReplaceDialog::FindReplaceDialog(QWidget *parent)
    : QDialog(parent) {
  setWindowTitle(tr("Find & Replace"));
  setupUi();
}

void FindReplaceDialog::setupUi() {
  auto *layout = new QGridLayout(this);

  // Search row
  layout->addWidget(new QLabel(tr("Find:")), 0, 0);
  m_searchField = new QLineEdit(this);
  m_searchField->setMinimumWidth(200);
  layout->addWidget(m_searchField, 0, 1);

  m_findNextBtn = new QPushButton(tr("Find Next"), this);
  layout->addWidget(m_findNextBtn, 0, 2);

  // Replace row
  m_replaceLabel = new QLabel(tr("Replace:"));
  layout->addWidget(m_replaceLabel, 1, 0);
  m_replaceField = new QLineEdit(this);
  layout->addWidget(m_replaceField, 1, 1);

  m_replaceBtn = new QPushButton(tr("Replace"), this);
  layout->addWidget(m_replaceBtn, 1, 2);

  m_replaceAllBtn = new QPushButton(tr("Replace All"), this);
  layout->addWidget(m_replaceAllBtn, 2, 2);

  // Options row
  m_caseSensitiveCheck = new QCheckBox(tr("Case Sensitive"), this);
  layout->addWidget(m_caseSensitiveCheck, 2, 0, 1, 2);

  m_wrapAroundCheck = new QCheckBox(tr("Wrap Around"), this);
  m_wrapAroundCheck->setChecked(true);
  layout->addWidget(m_wrapAroundCheck, 3, 0, 1, 2);

  // Close button
  m_closeBtn = new QPushButton(tr("Close"), this);
  layout->addWidget(m_closeBtn, 3, 2);

  // Connections
  connect(m_findNextBtn, &QPushButton::clicked, this,
          &FindReplaceDialog::onFindNext);
  connect(m_replaceBtn, &QPushButton::clicked, this,
          &FindReplaceDialog::onReplace);
  connect(m_replaceAllBtn, &QPushButton::clicked, this,
          &FindReplaceDialog::onReplaceAll);
  connect(m_closeBtn, &QPushButton::clicked, this, &QDialog::close);

  // Allow Enter to trigger Find Next
  connect(m_searchField, &QLineEdit::returnPressed, this,
          &FindReplaceDialog::onFindNext);

  setLayout(layout);
}

void FindReplaceDialog::showFind() {
  m_replaceLabel->hide();
  m_replaceField->hide();
  m_replaceBtn->hide();
  m_replaceAllBtn->hide();
  setWindowTitle(tr("Find"));
  show();
  raise();
  m_searchField->setFocus();
  m_searchField->selectAll();
}

void FindReplaceDialog::showReplace() {
  m_replaceLabel->show();
  m_replaceField->show();
  m_replaceBtn->show();
  m_replaceAllBtn->show();
  setWindowTitle(tr("Find & Replace"));
  show();
  raise();
  m_searchField->setFocus();
  m_searchField->selectAll();
}

QString FindReplaceDialog::searchText() const {
  return m_searchField->text();
}

QString FindReplaceDialog::replaceText() const {
  return m_replaceField->text();
}

bool FindReplaceDialog::caseSensitive() const {
  return m_caseSensitiveCheck->isChecked();
}

bool FindReplaceDialog::wrapAround() const {
  return m_wrapAroundCheck->isChecked();
}

void FindReplaceDialog::onFindNext() {
  QString text = m_searchField->text();
  if (!text.isEmpty()) {
    emit findRequested(text, caseSensitive(), wrapAround());
  }
}

void FindReplaceDialog::onReplace() {
  QString find = m_searchField->text();
  QString replace = m_replaceField->text();
  if (!find.isEmpty()) {
    emit replaceRequested(find, replace, caseSensitive());
  }
}

void FindReplaceDialog::onReplaceAll() {
  QString find = m_searchField->text();
  QString replace = m_replaceField->text();
  if (!find.isEmpty()) {
    emit replaceAllRequested(find, replace, caseSensitive());
  }
}
