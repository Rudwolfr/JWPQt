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

#include "moreinfodialog.h"
#include <QFont>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSettings>

//-------------------------------------------------------------------
//  Complete catalog of all 29 displayable fields
//-------------------------------------------------------------------
const QVector<InfoFieldDef> &infoFieldCatalog() {
  static const QVector<InfoFieldDef> catalog = {
    // --- Fixed (INFO_FIXED) ---
    { "radical",       QObject::tr("Radical"),            INFO_FIXED   },
    { "classical",     QObject::tr("Classical Radical"),   INFO_FIXED   },
    { "strokes",       QObject::tr("Strokes"),            INFO_FIXED   },
    { "grade",         QObject::tr("Grade"),              INFO_FIXED   },
    { "nelson",        QObject::tr("Nelson"),             INFO_FIXED   },
    { "new_nelson",    QObject::tr("New Nelson (Haig)"),  INFO_FIXED   },
    { "halpern",       QObject::tr("Halpern"),            INFO_FIXED   },
    { "skip",          QObject::tr("SKIP"),               INFO_FIXED   },
    // --- Strings (INFO_STRINGS) ---
    { "on_yomi",       QObject::tr("On-yomi"),            INFO_STRINGS },
    { "kun_yomi",      QObject::tr("Kun-yomi"),           INFO_STRINGS },
    { "meanings",      QObject::tr("Meanings"),           INFO_STRINGS },
    { "nanori",        QObject::tr("Nanori"),             INFO_STRINGS },
    { "pinyin",        QObject::tr("Pinyin"),             INFO_STRINGS },
    { "korean",        QObject::tr("Korean"),             INFO_STRINGS },
    // --- Extended (INFO_EXTEND) ---
    { "morohashi",     QObject::tr("Morohashi"),          INFO_EXTEND  },
    { "spahn",         QObject::tr("Spahn & Hadamitzky"), INFO_EXTEND  },
    { "four_corners",  QObject::tr("Four Corners"),       INFO_EXTEND  },
    { "frequency",     QObject::tr("Frequency"),          INFO_EXTEND  },
    { "sh_kana",       QObject::tr("S&H Kana & Kanji"),   INFO_EXTEND  },
    { "henshall",      QObject::tr("Henshall"),           INFO_EXTEND  },
    { "gakken",        QObject::tr("Gakken"),             INFO_EXTEND  },
    { "heisig",        QObject::tr("Heisig"),             INFO_EXTEND  },
    { "oneill",        QObject::tr("O'Neill"),            INFO_EXTEND  },
    { "oneill_ek",     QObject::tr("O'Neill Essential"),  INFO_EXTEND  },
    { "halpern_kld",   QObject::tr("Halpern KLD"),        INFO_EXTEND  },
    { "deroo",         QObject::tr("De Roo"),             INFO_EXTEND  },
    { "readwrite",     QObject::tr("Read/Write Guide"),   INFO_EXTEND  },
    { "tuttlecard",    QObject::tr("Tuttle Cards"),       INFO_EXTEND  },
    { "kanjiway",      QObject::tr("Kanji Way"),          INFO_EXTEND  },
    { "kanjicontext",  QObject::tr("Kanji in Context"),   INFO_EXTEND  },
    { "kanjiguide",    QObject::tr("Compact Guide"),      INFO_EXTEND  },
    { "busypeople",    QObject::tr("Busy People"),        INFO_EXTEND  },
  };
  return catalog;
}

//===================================================================
//  Constructor / Destructor
//===================================================================

MoreInfoDialog::MoreInfoDialog(QWidget *parent)
    : QDialog(parent, Qt::Tool | Qt::WindowStaysOnTopHint),
      m_infoData(nullptr),
      m_showEmpty(false) {
  setWindowTitle(tr("More Info"));
  setupUI();
  loadSettings();
}

MoreInfoDialog::~MoreInfoDialog() {
  saveSettings();
}

//===================================================================
//  Setup the two-page stacked UI
//===================================================================

void MoreInfoDialog::setupUI() {
  QVBoxLayout *outerLayout = new QVBoxLayout(this);
  outerLayout->setContentsMargins(6, 6, 6, 6);
  outerLayout->setSpacing(4);

  m_stack = new QStackedWidget(this);

  // ===============================================================
  //  Page 0 — Info display
  // ===============================================================
  m_infoPage = new QWidget(m_stack);
  QVBoxLayout *infoLayout = new QVBoxLayout(m_infoPage);
  infoLayout->setContentsMargins(0, 0, 0, 0);
  infoLayout->setSpacing(4);

  // Large character label
  m_infoCharLabel = new QLabel(QString::fromUtf8("—"), m_infoPage);
  QFont bigFont("Noto Sans CJK JP", 36);
  bigFont.setStyleHint(QFont::System);
  m_infoCharLabel->setFont(bigFont);
  m_infoCharLabel->setAlignment(Qt::AlignCenter);
  m_infoCharLabel->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
  m_infoCharLabel->setMinimumHeight(60);
  m_infoCharLabel->setMaximumHeight(80);
  infoLayout->addWidget(m_infoCharLabel);

  // Info table (Label, Value)
  m_infoTable = new QTableWidget(0, 2, m_infoPage);
  m_infoTable->setHorizontalHeaderLabels({tr("Field"), tr("Value")});
  m_infoTable->horizontalHeader()->setStretchLastSection(true);
  m_infoTable->horizontalHeader()->setSectionResizeMode(
      0, QHeaderView::ResizeToContents);
  m_infoTable->verticalHeader()->setVisible(false);
  m_infoTable->setEditTriggers(QAbstractItemView::NoEditTriggers);
  m_infoTable->setSelectionMode(QAbstractItemView::SingleSelection);
  m_infoTable->setAlternatingRowColors(true);
  QFont tableFont("Noto Sans CJK JP", 10);
  tableFont.setStyleHint(QFont::System);
  m_infoTable->setFont(tableFont);
  infoLayout->addWidget(m_infoTable, 1);

  // Configure button
  m_configureBtn = new QPushButton(tr("Configure…"), m_infoPage);
  infoLayout->addWidget(m_configureBtn);
  connect(m_configureBtn, &QPushButton::clicked,
          this, &MoreInfoDialog::switchToConfigure);

  m_stack->addWidget(m_infoPage);

  // ===============================================================
  //  Page 1 — Configure which fields to show
  // ===============================================================
  m_configPage = new QWidget(m_stack);
  QVBoxLayout *configLayout = new QVBoxLayout(m_configPage);
  configLayout->setContentsMargins(0, 0, 0, 0);
  configLayout->setSpacing(4);

  // Scrollable checkbox list
  m_configScroll = new QScrollArea(m_configPage);
  m_configScroll->setWidgetResizable(true);
  m_configScroll->setFrameShape(QFrame::NoFrame);

  m_configContainer = new QWidget(m_configScroll);
  m_configLayout = new QVBoxLayout(m_configContainer);
  m_configLayout->setContentsMargins(4, 4, 4, 4);
  m_configLayout->setSpacing(2);

  const QVector<InfoFieldDef> &catalog = infoFieldCatalog();
  m_fieldCheckboxes.reserve(catalog.size());
  for (const InfoFieldDef &def : catalog) {
    QCheckBox *cb = new QCheckBox(def.label, m_configContainer);
    cb->setProperty("fieldKey", def.key);
    m_configLayout->addWidget(cb);
    m_fieldCheckboxes.append(cb);
  }

  m_configLayout->addStretch();
  m_configScroll->setWidget(m_configContainer);
  configLayout->addWidget(m_configScroll, 1);

  // Separator
  QFrame *sep = new QFrame(m_configPage);
  sep->setFrameShape(QFrame::HLine);
  sep->setFrameShadow(QFrame::Sunken);
  configLayout->addWidget(sep);

  // Show empty checkbox
  m_showEmptyCheckbox = new QCheckBox(tr("Show fields with no data"),
                                       m_configPage);
  configLayout->addWidget(m_showEmptyCheckbox);
  connect(m_showEmptyCheckbox, &QCheckBox::toggled,
          this, &MoreInfoDialog::onShowEmptyToggled);

  // Button row: All On | All Off | Done
  QHBoxLayout *btnRow = new QHBoxLayout();
  btnRow->setSpacing(4);

  m_allOnBtn  = new QPushButton(tr("All On"),  m_configPage);
  m_allOffBtn = new QPushButton(tr("All Off"), m_configPage);
  m_doneBtn   = new QPushButton(tr("Done"),    m_configPage);

  btnRow->addWidget(m_allOnBtn);
  btnRow->addWidget(m_allOffBtn);
  btnRow->addStretch();
  btnRow->addWidget(m_doneBtn);
  configLayout->addLayout(btnRow);

  connect(m_allOnBtn,  &QPushButton::clicked,
          this, &MoreInfoDialog::onSelectAll);
  connect(m_allOffBtn, &QPushButton::clicked,
          this, &MoreInfoDialog::onSelectNone);
  connect(m_doneBtn,   &QPushButton::clicked,
          this, &MoreInfoDialog::switchToInfo);

  m_stack->addWidget(m_configPage);

  // Start on info page
  m_stack->setCurrentIndex(0);
  outerLayout->addWidget(m_stack);

  // Reasonable default size
  resize(340, 480);
}

//===================================================================
//  Page switching
//===================================================================

void MoreInfoDialog::switchToConfigure() {
  // Sync checkboxes with current visibility set
  for (QCheckBox *cb : m_fieldCheckboxes) {
    QString key = cb->property("fieldKey").toString();
    cb->setChecked(m_visibleFields.contains(key));
  }
  m_showEmptyCheckbox->setChecked(m_showEmpty);
  m_stack->setCurrentIndex(1);
}

void MoreInfoDialog::switchToInfo() {
  // Collect checked fields
  m_visibleFields.clear();
  for (QCheckBox *cb : m_fieldCheckboxes) {
    if (cb->isChecked()) {
      m_visibleFields.insert(cb->property("fieldKey").toString());
    }
  }
  m_showEmpty = m_showEmptyCheckbox->isChecked();
  saveSettings();
  refreshInfoTable();
  m_stack->setCurrentIndex(0);
}

void MoreInfoDialog::onSelectAll() {
  for (QCheckBox *cb : m_fieldCheckboxes) {
    cb->setChecked(true);
  }
}

void MoreInfoDialog::onSelectNone() {
  for (QCheckBox *cb : m_fieldCheckboxes) {
    cb->setChecked(false);
  }
}

void MoreInfoDialog::onShowEmptyToggled(bool checked) {
  m_showEmpty = checked;
}

//===================================================================
//  Settings persistence
//===================================================================

void MoreInfoDialog::loadSettings() {
  QSettings settings("JWPce", "JWPQt");
  settings.beginGroup("MoreInfoDialog");

  m_showEmpty = settings.value("showEmpty", false).toBool();

  // Default: show everything
  const QVector<InfoFieldDef> &catalog = infoFieldCatalog();
  QStringList savedFields = settings.value("visibleFields").toStringList();

  if (savedFields.isEmpty()) {
    // First run: all fields visible
    for (const InfoFieldDef &def : catalog) {
      m_visibleFields.insert(def.key);
    }
  } else {
    for (const QString &key : savedFields) {
      m_visibleFields.insert(key);
    }
  }

  settings.endGroup();
}

void MoreInfoDialog::saveSettings() {
  QSettings settings("JWPce", "JWPQt");
  settings.beginGroup("MoreInfoDialog");
  settings.setValue("showEmpty", m_showEmpty);
  settings.setValue("visibleFields",
                    QStringList(m_visibleFields.begin(), m_visibleFields.end()));
  settings.endGroup();
}

//===================================================================
//  Set / clear current record
//===================================================================

void MoreInfoDialog::setRecord(const KanjiInfoRecord &rec,
                                KanjiInfoData *infoData) {
  m_record   = rec;
  m_infoData = infoData;
  if (m_infoData && m_record.valid) {
    m_infoData->ensureLoaded(m_record, INFO_ALL);
  }

  if (m_record.valid && m_record.unicode) {
    m_infoCharLabel->setText(QString(QChar(m_record.unicode)));
  } else {
    m_infoCharLabel->setText(QString::fromUtf8("—"));
  }

  refreshInfoTable();
}

void MoreInfoDialog::clearRecord() {
  m_record.clear();
  m_infoCharLabel->setText(QString::fromUtf8("—"));
  m_infoTable->setRowCount(0);
}

//===================================================================
//  Refresh the info table from the current record
//===================================================================

void MoreInfoDialog::refreshInfoTable() {
  m_infoTable->setRowCount(0);

  if (!m_record.valid) return;

  const QVector<InfoFieldDef> &catalog = infoFieldCatalog();

  for (const InfoFieldDef &def : catalog) {
    // Skip fields the user has hidden
    if (!m_visibleFields.contains(def.key)) continue;

    QString value = fieldValue(m_record, def.key);

    // Skip empty values unless "show empty" is on
    if (value.isEmpty() && !m_showEmpty) continue;

    int row = m_infoTable->rowCount();
    m_infoTable->insertRow(row);

    QTableWidgetItem *labelItem = new QTableWidgetItem(def.label);
    QFont boldFont = labelItem->font();
    boldFont.setBold(true);
    labelItem->setFont(boldFont);

    QTableWidgetItem *valueItem = new QTableWidgetItem(
        value.isEmpty() ? QString::fromUtf8("—") : value);

    m_infoTable->setItem(row, 0, labelItem);
    m_infoTable->setItem(row, 1, valueItem);
  }

  m_infoTable->resizeRowsToContents();
}

//===================================================================
//  Map a field key to a formatted value string
//===================================================================

QString MoreInfoDialog::fieldValue(const KanjiInfoRecord &rec,
                                    const QString &key) const {
  // --- Fixed fields ---
  if (key == "radical") {
    if (!rec.bushu) return QString();
    QChar glyph = KanjiInfoData::bushuSymbol(rec.bushu);
    return QString("%1 %2").arg(glyph).arg(rec.bushu);
  }
  if (key == "classical") {
    if (!rec.classical || rec.classical == rec.bushu) return QString();
    QChar glyph = KanjiInfoData::bushuSymbol(rec.classical);
    return QString("%1 %2").arg(glyph).arg(rec.classical);
  }
  if (key == "strokes") {
    return rec.strokes ? QString::number(rec.strokes) : QString();
  }
  if (key == "grade") {
    return rec.grade ? QString::number(rec.grade) : QString();
  }
  if (key == "nelson") {
    return rec.nelson ? QString::number(rec.nelson) : QString();
  }
  if (key == "new_nelson") {
    return rec.haig ? QString::number(rec.haig) : QString();
  }
  if (key == "halpern") {
    return rec.halpern ? QString::number(rec.halpern) : QString();
  }
  if (key == "skip") {
    return rec.skipString();
  }

  // --- String fields ---
  if (key == "on_yomi") {
    return rec.on_yomi.join(", ");
  }
  if (key == "kun_yomi") {
    return rec.kun_yomi.join(", ");
  }
  if (key == "meanings") {
    return rec.meanings.join("; ");
  }
  if (key == "nanori") {
    return rec.nanori.join(", ");
  }
  if (key == "pinyin") {
    return rec.pinyin;
  }
  if (key == "korean") {
    return rec.korean;
  }

  // --- Extended fields ---
  if (!rec.hasExtend) return QString();

  if (key == "morohashi")    return rec.morohashiString();
  if (key == "spahn") {
    QString s = rec.spahnString();
    if (!s.isEmpty() && rec.sh_kana)
      s += QString("  (%1)").arg(rec.sh_kana);
    return s;
  }
  if (key == "four_corners") return rec.fourCornersString();
  if (key == "frequency")    return rec.freq    ? QString::number(rec.freq)    : QString();
  if (key == "sh_kana")      return rec.sh_kana ? QString::number(rec.sh_kana) : QString();
  if (key == "henshall")     return rec.henshall     ? QString::number(rec.henshall)     : QString();
  if (key == "gakken")       return rec.gakken       ? QString::number(rec.gakken)       : QString();
  if (key == "heisig")       return rec.heisig       ? QString::number(rec.heisig)       : QString();
  if (key == "oneill")       return rec.oneill       ? QString::number(rec.oneill)       : QString();
  if (key == "oneill_ek")    return rec.oneill_ek    ? QString::number(rec.oneill_ek)    : QString();
  if (key == "halpern_kld")  return rec.halpern_kld  ? QString::number(rec.halpern_kld)  : QString();
  if (key == "deroo")        return rec.deroo        ? QString::number(rec.deroo)        : QString();
  if (key == "readwrite")    return rec.readwrite    ? QString::number(rec.readwrite)    : QString();
  if (key == "tuttlecard")   return rec.tuttlecard   ? QString::number(rec.tuttlecard)   : QString();
  if (key == "kanjiway")     return rec.kanjiway     ? QString::number(rec.kanjiway)     : QString();
  if (key == "kanjicontext") return rec.kanjicontext ? QString::number(rec.kanjicontext) : QString();
  if (key == "kanjiguide")   return rec.kanjiguide   ? QString::number(rec.kanjiguide)   : QString();
  if (key == "busypeople")   return rec.busyPeopleString();

  return QString();
}
