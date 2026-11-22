//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Kanji Information Panel                        //
//                                                                   //
//  Ported from jwp_info.cpp by Glenn Rosenthal.                    //
//                                                                   //
//===================================================================//

#include "kanjiinfo.h"
#include <QApplication>
#include <QClipboard>
#include <QFont>
#include <QFormLayout>
#include <QFrame>
#include <QGroupBox>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QWidget>

KanjiInfo::KanjiInfo(QWidget *parent)
    : QDockWidget(tr("Kanji Info"), parent),
      m_infoData(nullptr), m_lastDict(nullptr) {
  setAllowedAreas(Qt::LeftDockWidgetArea | Qt::RightDockWidgetArea);
  setupUI();
}

KanjiInfo::~KanjiInfo() {
  delete m_infoData;
}

//-------------------------------------------------------------------
//  Load the kanjinfo.dat binary database
//-------------------------------------------------------------------
bool KanjiInfo::loadInfoFile(const QString &path) {
  if (!m_infoData) {
    m_infoData = new KanjiInfoData();
  }
  return m_infoData->loadFile(path);
}

//-------------------------------------------------------------------
//  Setup the dock widget UI
//-------------------------------------------------------------------
void KanjiInfo::setupUI() {
  QWidget *container = new QWidget(this);

  QVBoxLayout *mainLayout = new QVBoxLayout(container);
  mainLayout->setSpacing(4);
  mainLayout->setContentsMargins(6, 6, 6, 6);

  // --- Large character display (clickable for double-click insert) ---
  m_charLabel = new ClickableLabel(QString::fromUtf8("—"), container);
  QFont bigFont("Noto Sans CJK JP", 48);
  bigFont.setStyleHint(QFont::System);
  m_charLabel->setFont(bigFont);
  m_charLabel->setAlignment(Qt::AlignCenter);
  m_charLabel->setFrameStyle(QFrame::StyledPanel | QFrame::Sunken);
  m_charLabel->setMinimumHeight(80);
  m_charLabel->setMaximumHeight(100);
  m_charLabel->setToolTip(tr("Double-click to insert into editor"));
  connect(m_charLabel, &ClickableLabel::doubleClicked, this, [this]() {
    QString text = m_charLabel->text();
    if (!text.isEmpty() && text != QString::fromUtf8("—"))
      emit insertKanjiRequested(text);
  });

  // Clipboard button alongside the big character
  m_clipboardBtn = new QPushButton(tr("📋 Clipboard"), container);
  m_clipboardBtn->setToolTip(
      tr("Look up the first character from the clipboard"));
  connect(m_clipboardBtn, &QPushButton::clicked,
          this, &KanjiInfo::onClipboardClicked);

  QHBoxLayout *topRow = new QHBoxLayout();
  topRow->addWidget(m_charLabel, 1);
  topRow->addWidget(m_clipboardBtn, 0, Qt::AlignTop);
  mainLayout->addLayout(topRow);

  // --- Character type ---
  m_typeLabel = new QLabel(container);
  m_typeLabel->setAlignment(Qt::AlignCenter);
  m_typeLabel->setStyleSheet("color: #666; font-style: italic;");
  mainLayout->addWidget(m_typeLabel);

  // --- Code points group ---
  QGroupBox *codeGroup = new QGroupBox(tr("Code Points"), container);
  QFormLayout *codeLayout = new QFormLayout(codeGroup);
  codeLayout->setSpacing(2);
  codeLayout->setContentsMargins(4, 4, 4, 4);

  m_jisLabel     = new QLabel(QString::fromUtf8("—"), codeGroup);
  m_sjisLabel    = new QLabel(QString::fromUtf8("—"), codeGroup);
  m_unicodeLabel = new QLabel(QString::fromUtf8("—"), codeGroup);

  codeLayout->addRow(tr("JIS:"), m_jisLabel);
  codeLayout->addRow(tr("Shift-JIS:"), m_sjisLabel);
  codeLayout->addRow(tr("Unicode:"), m_unicodeLabel);
  mainLayout->addWidget(codeGroup);

  // --- Kanji details group ---
  QGroupBox *detailGroup = new QGroupBox(tr("Character Details"), container);
  QFormLayout *detailLayout = new QFormLayout(detailGroup);
  detailLayout->setSpacing(2);
  detailLayout->setContentsMargins(4, 4, 4, 4);

  m_bushuLabel   = new QLabel(QString::fromUtf8("—"), detailGroup);
  m_strokesLabel = new QLabel(QString::fromUtf8("—"), detailGroup);
  m_gradeLabel   = new QLabel(QString::fromUtf8("—"), detailGroup);
  m_nelsonLabel  = new QLabel(QString::fromUtf8("—"), detailGroup);
  m_halpernLabel = new QLabel(QString::fromUtf8("—"), detailGroup);
  m_skipLabel    = new QLabel(QString::fromUtf8("—"), detailGroup);

  detailLayout->addRow(tr("Radical:"), m_bushuLabel);
  detailLayout->addRow(tr("Strokes:"), m_strokesLabel);
  detailLayout->addRow(tr("Grade:"), m_gradeLabel);
  detailLayout->addRow(tr("Nelson:"), m_nelsonLabel);
  detailLayout->addRow(tr("Halpern:"), m_halpernLabel);
  detailLayout->addRow(tr("SKIP:"), m_skipLabel);
  mainLayout->addWidget(detailGroup);

  // --- Extended references group ---
  QGroupBox *extGroup = new QGroupBox(tr("Extended Info"), container);
  QFormLayout *extLayout = new QFormLayout(extGroup);
  extLayout->setSpacing(2);
  extLayout->setContentsMargins(4, 4, 4, 4);

  m_morohashiLabel   = new QLabel(QString::fromUtf8("—"), extGroup);
  m_spahnLabel       = new QLabel(QString::fromUtf8("—"), extGroup);
  m_fourCornersLabel = new QLabel(QString::fromUtf8("—"), extGroup);
  m_freqLabel        = new QLabel(QString::fromUtf8("—"), extGroup);

  extLayout->addRow(tr("Morohashi:"), m_morohashiLabel);
  extLayout->addRow(tr("Spahn:"), m_spahnLabel);
  extLayout->addRow(tr("4 Corners:"), m_fourCornersLabel);
  extLayout->addRow(tr("Frequency:"), m_freqLabel);
  mainLayout->addWidget(extGroup);

  // --- Readings and meanings ---
  QGroupBox *readGroup = new QGroupBox(tr("Readings && Meanings"), container);
  QVBoxLayout *readLayout = new QVBoxLayout(readGroup);
  readLayout->setContentsMargins(4, 4, 4, 4);

  m_readingsList = new QListWidget(readGroup);
  m_readingsList->setAlternatingRowColors(true);
  m_readingsList->setSelectionMode(QAbstractItemView::NoSelection);
  m_readingsList->setMinimumHeight(80);
  QFont listFont("Noto Sans CJK JP", 10);
  listFont.setStyleHint(QFont::System);
  m_readingsList->setFont(listFont);
  connect(m_readingsList, &QListWidget::itemDoubleClicked,
          this, &KanjiInfo::onReadingsDoubleClicked);
  readLayout->addWidget(m_readingsList);
  mainLayout->addWidget(readGroup);

  // --- Hint ---
  m_hintLabel = new QLabel(
      tr("<i>Move cursor over a kanji character</i>"), container);
  m_hintLabel->setAlignment(Qt::AlignCenter);
  m_hintLabel->setWordWrap(true);
  mainLayout->addWidget(m_hintLabel);

  // --- More Info button ---
  m_moreInfoBtn = new QPushButton(tr("More Info\u2026"), container);
  mainLayout->addWidget(m_moreInfoBtn);
  connect(m_moreInfoBtn, &QPushButton::clicked,
          this, &KanjiInfo::moreInfoRequested);

  // Put everything in a scroll area for narrow dock widths
  m_scrollArea = new QScrollArea(this);
  m_scrollArea->setWidget(container);
  m_scrollArea->setWidgetResizable(true);
  m_scrollArea->setFrameShape(QFrame::NoFrame);
  setWidget(m_scrollArea);

  // Set a reasonable minimum width
  setMinimumWidth(220);
}

//-------------------------------------------------------------------
//  Main entry: display info for a character
//-------------------------------------------------------------------
void KanjiInfo::showKanji(QChar ch, KanjiDictionary *dict) {
  m_lastDict = dict;  // Store for clipboard re-lookups

  if (ch.isNull() || ch.unicode() < 0x0080) {
    // ASCII or null — clear
    clear();
    return;
  }

  ushort u = ch.unicode();

  // Try the kanjinfo.dat database first
  if (m_infoData && m_infoData->isLoaded()) {
    KanjiInfoRecord rec = m_infoData->getInfo(ch, INFO_FIXED);
    if (rec.valid) {
      m_infoData->ensureLoaded(rec, INFO_ALL);
      showKanjiFromDatabase(ch, rec);
      return;
    }
  }

  // Handle kana
  if ((u >= 0x3041 && u <= 0x3096) || (u >= 0x30A1 && u <= 0x30F6)) {
    showKanaInfo(ch);
    return;
  }

  // Handle Greek / Cyrillic characters
  if ((u >= 0x0391 && u <= 0x03C9) || (u >= 0x0410 && u <= 0x044F)) {
    showGreekCyrillicInfo(ch);
    return;
  }

  // Fallback to dictionary lookup for kanji without kanjinfo data
  showBasicInfo(ch, dict);
}

//-------------------------------------------------------------------
//  Display full information from the kanjinfo.dat database
//-------------------------------------------------------------------
void KanjiInfo::showKanjiFromDatabase(QChar ch,
                                       const KanjiInfoRecord &rec) {
  m_hintLabel->setVisible(false);

  // Character display
  m_charLabel->setText(QString(ch));

  // Character type (uses JIS row for accurate Level 1/2 classification)
  m_typeLabel->setText(KanjiInfoData::charTypeName(ch, rec.jis));

  // Code points
  if (rec.jis)
    m_jisLabel->setText(
        QString("%1 (%2)")
            .arg(rec.jis, 4, 16, QChar('0')).toUpper()
            .arg(rec.jis | 0x8080, 4, 16, QChar('0')).toUpper());
  else
    m_jisLabel->setText(QString::fromUtf8("—"));

  if (rec.sjis)
    m_sjisLabel->setText(
        QString("%1").arg(rec.sjis, 4, 16, QChar('0')).toUpper());
  else
    m_sjisLabel->setText(QString::fromUtf8("—"));

  m_unicodeLabel->setText(
      QString("U+%1").arg(rec.unicode, 4, 16, QChar('0')).toUpper());

  // Radical (number + glyph, with classical radical if different)
  if (rec.bushu) {
    QChar radGlyph = KanjiInfoData::bushuSymbol(rec.bushu);
    QString bushuStr = QString("%1 %2").arg(radGlyph).arg(rec.bushu);
    if (rec.classical && rec.classical != rec.bushu) {
      QChar classGlyph = KanjiInfoData::bushuSymbol(rec.classical);
      bushuStr += QString("  (%1 %2)").arg(classGlyph).arg(rec.classical);
    }
    m_bushuLabel->setText(bushuStr);
  } else {
    m_bushuLabel->setText(QString::fromUtf8("—"));
  }

  // Strokes
  if (rec.strokes)
    m_strokesLabel->setText(QString::number(rec.strokes));
  else
    m_strokesLabel->setText(QString::fromUtf8("—"));

  // Grade
  if (rec.grade)
    m_gradeLabel->setText(QString::number(rec.grade));
  else
    m_gradeLabel->setText(QString::fromUtf8("—"));

  // Nelson
  if (rec.nelson || rec.haig) {
    QString s;
    if (rec.nelson) s = QString::number(rec.nelson);
    if (rec.haig) {
      if (!s.isEmpty()) s += "  ";
      s += QString("(New: %1)").arg(rec.haig);
    }
    m_nelsonLabel->setText(s);
  } else {
    m_nelsonLabel->setText(QString::fromUtf8("—"));
  }

  // Halpern
  if (rec.halpern)
    m_halpernLabel->setText(QString::number(rec.halpern));
  else
    m_halpernLabel->setText(QString::fromUtf8("—"));

  // SKIP
  QString skipStr = rec.skipString();
  m_skipLabel->setText(skipStr.isEmpty() ? QString::fromUtf8("—") : skipStr);

  // --- Extended data ---
  if (rec.hasExtend) {
    QString moro = rec.morohashiString();
    m_morohashiLabel->setText(moro.isEmpty() ? QString::fromUtf8("—") : moro);

    QString spahn = rec.spahnString();
    if (!spahn.isEmpty() && rec.sh_kana) {
      spahn += QString("  (%1)").arg(rec.sh_kana);
    }
    m_spahnLabel->setText(spahn.isEmpty() ? QString::fromUtf8("—") : spahn);

    QString fc = rec.fourCornersString();
    m_fourCornersLabel->setText(fc.isEmpty() ? QString::fromUtf8("—") : fc);

    if (rec.freq)
      m_freqLabel->setText(QString::number(rec.freq));
    else
      m_freqLabel->setText(QString::fromUtf8("—"));
  } else {
    m_morohashiLabel->setText(QString::fromUtf8("—"));
    m_spahnLabel->setText(QString::fromUtf8("—"));
    m_fourCornersLabel->setText(QString::fromUtf8("—"));
    m_freqLabel->setText(QString::fromUtf8("—"));
  }

  // --- Readings and meanings ---
  m_readingsList->clear();

  if (!rec.meanings.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Meanings —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#2060A0"));
    m_readingsList->addItem(header);

    for (const QString &m : rec.meanings) {
      m_readingsList->addItem(m);
    }
  }

  if (!rec.on_yomi.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— On-yomi —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#A02060"));
    m_readingsList->addItem(header);

    for (const QString &r : rec.on_yomi) {
      m_readingsList->addItem(r);
    }
  }

  if (!rec.kun_yomi.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Kun-yomi —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#20A060"));
    m_readingsList->addItem(header);

    for (const QString &r : rec.kun_yomi) {
      m_readingsList->addItem(r);
    }
  }

  if (!rec.nanori.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Nanori —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#6020A0"));
    m_readingsList->addItem(header);

    for (const QString &r : rec.nanori) {
      m_readingsList->addItem(r);
    }
  }

  if (!rec.pinyin.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Pinyin —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    m_readingsList->addItem(header);
    m_readingsList->addItem(rec.pinyin);
  }

  if (!rec.korean.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Korean —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    m_readingsList->addItem(header);
    m_readingsList->addItem(rec.korean);
  }

  // Additional extended dict references as info items
  QStringList extras;
  if (rec.henshall)     extras << tr("Henshall: %1").arg(rec.henshall);
  if (rec.gakken)       extras << tr("Gakken: %1").arg(rec.gakken);
  if (rec.heisig)       extras << tr("Heisig: %1").arg(rec.heisig);
  if (rec.oneill)       extras << tr("O'Neill: %1").arg(rec.oneill);
  if (rec.oneill_ek)    extras << tr("O'Neill EK: %1").arg(rec.oneill_ek);
  if (rec.halpern_kld)  extras << tr("Halpern KLD: %1").arg(rec.halpern_kld);
  if (rec.deroo)        extras << tr("De Roo: %1").arg(rec.deroo);
  if (rec.readwrite)    extras << tr("Read/Write: %1").arg(rec.readwrite);
  if (rec.tuttlecard)   extras << tr("Tuttle Cards: %1").arg(rec.tuttlecard);
  if (rec.kanjiway)     extras << tr("Kanji Way: %1").arg(rec.kanjiway);
  if (rec.kanjicontext) extras << tr("Kanji Context: %1").arg(rec.kanjicontext);
  if (rec.kanjiguide)   extras << tr("Compact Guide: %1").arg(rec.kanjiguide);
  if (rec.busypeople) {
    extras << tr("Busy People: %1").arg(rec.busyPeopleString());
  }

  if (!extras.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Dict References —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#808080"));
    m_readingsList->addItem(header);

    for (const QString &e : extras) {
      m_readingsList->addItem(e);
    }
  }

  // Cross-references
  if (!rec.xrefs.isEmpty()) {
    QListWidgetItem *header = new QListWidgetItem(tr("— Cross References —"));
    QFont hf = header->font();
    hf.setBold(true);
    header->setFont(hf);
    header->setForeground(QColor("#607080"));
    m_readingsList->addItem(header);

    for (const KanjiXRef &xref : rec.xrefs) {
      m_readingsList->addItem(KanjiInfoData::formatXref(xref));
    }
  }
}

//-------------------------------------------------------------------
//  Show info for kana characters (hiragana/katakana)
//-------------------------------------------------------------------
void KanjiInfo::showKanaInfo(QChar ch) {
  m_hintLabel->setVisible(false);
  m_charLabel->setText(QString(ch));

  ushort u = ch.unicode();
  if (u >= 0x3041 && u <= 0x3096)
    m_typeLabel->setText(tr("Hiragana"));
  else
    m_typeLabel->setText(tr("Katakana"));

  // Try to get JIS code from info data
  if (m_infoData && m_infoData->isLoaded()) {
    KanjiInfoRecord rec = m_infoData->getInfo(ch);
    if (rec.jis) {
      m_jisLabel->setText(
          QString("%1").arg(rec.jis, 4, 16, QChar('0')).toUpper());
      m_sjisLabel->setText(
          QString("%1").arg(rec.sjis, 4, 16, QChar('0')).toUpper());
    } else {
      m_jisLabel->setText(QString::fromUtf8("—"));
      m_sjisLabel->setText(QString::fromUtf8("—"));
    }
  } else {
    m_jisLabel->setText(QString::fromUtf8("—"));
    m_sjisLabel->setText(QString::fromUtf8("—"));
  }
  m_unicodeLabel->setText(
      QString("U+%1").arg(u, 4, 16, QChar('0')).toUpper());

  // Clear kanji-specific fields
  m_bushuLabel->setText(QString::fromUtf8("—"));
  m_strokesLabel->setText(QString::fromUtf8("—"));
  m_gradeLabel->setText(QString::fromUtf8("—"));
  m_nelsonLabel->setText(QString::fromUtf8("—"));
  m_halpernLabel->setText(QString::fromUtf8("—"));
  m_skipLabel->setText(QString::fromUtf8("—"));
  m_morohashiLabel->setText(QString::fromUtf8("—"));
  m_spahnLabel->setText(QString::fromUtf8("—"));
  m_fourCornersLabel->setText(QString::fromUtf8("—"));
  m_freqLabel->setText(QString::fromUtf8("—"));

  m_readingsList->clear();

  // Show kana type and romaji
  QString kanaType = (u >= 0x3041 && u <= 0x3096)
      ? tr("Hiragana syllable") : tr("Katakana syllable");
  QString romaji = KanjiInfoData::kanaToRomaji(ch);
  if (!romaji.isEmpty()) {
    m_readingsList->addItem(
        QString("(%1:  %2)").arg(kanaType, romaji));
  } else {
    m_readingsList->addItem(QString("(%1)").arg(kanaType));
  }
}

//-------------------------------------------------------------------
//  Fallback: show basic info using EDICT dictionary
//-------------------------------------------------------------------
void KanjiInfo::showBasicInfo(QChar ch, KanjiDictionary *dict) {
  m_hintLabel->setVisible(false);
  m_charLabel->setText(QString(ch));

  ushort u = ch.unicode();
  if (u >= 0x4E00 && u <= 0x9FFF)
    m_typeLabel->setText(tr("CJK Kanji"));
  else
    m_typeLabel->setText(tr("Character"));

  m_jisLabel->setText(QString::fromUtf8("—"));
  m_sjisLabel->setText(QString::fromUtf8("—"));
  m_unicodeLabel->setText(
      QString("U+%1").arg(u, 4, 16, QChar('0')).toUpper());

  m_bushuLabel->setText(QString::fromUtf8("—"));
  m_strokesLabel->setText(QString::fromUtf8("—"));
  m_gradeLabel->setText(QString::fromUtf8("—"));
  m_nelsonLabel->setText(QString::fromUtf8("—"));
  m_halpernLabel->setText(QString::fromUtf8("—"));
  m_skipLabel->setText(QString::fromUtf8("—"));
  m_morohashiLabel->setText(QString::fromUtf8("—"));
  m_spahnLabel->setText(QString::fromUtf8("—"));
  m_fourCornersLabel->setText(QString::fromUtf8("—"));
  m_freqLabel->setText(QString::fromUtf8("—"));

  m_readingsList->clear();

  if (dict) {
    QVector<DictionaryEntry> entries = dict->lookup(QString(ch));
    if (!entries.isEmpty()) {
      const DictionaryEntry &e = entries.first();
      if (!e.reading.isEmpty())
        m_readingsList->addItem(tr("Reading: %1").arg(e.reading));
      if (!e.meaning.isEmpty())
        m_readingsList->addItem(tr("Meaning: %1").arg(e.meaning));
    } else {
      m_readingsList->addItem(tr("(not in kanjinfo database)"));
    }
  } else {
    m_readingsList->addItem(tr("(kanjinfo.dat not loaded)"));
  }
}

//-------------------------------------------------------------------
//  Show info for Greek and Cyrillic characters
//-------------------------------------------------------------------
void KanjiInfo::showGreekCyrillicInfo(QChar ch) {
  m_hintLabel->setVisible(false);
  m_charLabel->setText(QString(ch));

  ushort u = ch.unicode();
  QString scriptName;
  QString letterName;

  if (u >= 0x0391 && u <= 0x03C9) {
    scriptName = (ch.isUpper()) ? tr("Greek (uppercase)") : tr("Greek (lowercase)");
    letterName = KanjiInfoData::greekName(ch);
  } else {
    scriptName = (ch.isUpper()) ? tr("Cyrillic (uppercase)") : tr("Cyrillic (lowercase)");
    letterName = KanjiInfoData::cyrillicName(ch);
  }

  m_typeLabel->setText(scriptName);

  // Try to get JIS code from info data
  if (m_infoData && m_infoData->isLoaded()) {
    KanjiInfoRecord rec = m_infoData->getInfo(ch);
    if (rec.jis) {
      m_jisLabel->setText(
          QString("%1").arg(rec.jis, 4, 16, QChar('0')).toUpper());
      m_sjisLabel->setText(
          QString("%1").arg(rec.sjis, 4, 16, QChar('0')).toUpper());
    } else {
      m_jisLabel->setText(QString::fromUtf8("—"));
      m_sjisLabel->setText(QString::fromUtf8("—"));
    }
  } else {
    m_jisLabel->setText(QString::fromUtf8("—"));
    m_sjisLabel->setText(QString::fromUtf8("—"));
  }
  m_unicodeLabel->setText(
      QString("U+%1").arg(u, 4, 16, QChar('0')).toUpper());

  // Clear kanji-specific fields
  m_bushuLabel->setText(QString::fromUtf8("—"));
  m_strokesLabel->setText(QString::fromUtf8("—"));
  m_gradeLabel->setText(QString::fromUtf8("—"));
  m_nelsonLabel->setText(QString::fromUtf8("—"));
  m_halpernLabel->setText(QString::fromUtf8("—"));
  m_skipLabel->setText(QString::fromUtf8("—"));
  m_morohashiLabel->setText(QString::fromUtf8("—"));
  m_spahnLabel->setText(QString::fromUtf8("—"));
  m_fourCornersLabel->setText(QString::fromUtf8("—"));
  m_freqLabel->setText(QString::fromUtf8("—"));

  m_readingsList->clear();
  if (!letterName.isEmpty()) {
    m_readingsList->addItem(
        tr("Letter name: %1").arg(letterName));
  }
}

//-------------------------------------------------------------------
//  Clipboard button: look up the first character on the clipboard
//-------------------------------------------------------------------
void KanjiInfo::onClipboardClicked() {
  QClipboard *clipboard = QApplication::clipboard();
  QString text = clipboard->text().trimmed();
  if (!text.isEmpty()) {
    showKanji(text.at(0), m_lastDict);
  }
}

//-------------------------------------------------------------------
//  Double-click on a reading item: emit the text for insertion
//-------------------------------------------------------------------
void KanjiInfo::onReadingsDoubleClicked(QListWidgetItem *item) {
  if (!item) return;
  QString text = item->text();
  // Skip header lines (they start with "—")
  if (text.startsWith(QString::fromUtf8("—"))) return;
  // Strip "Reading: " or "Meaning: " prefixes if present
  // Emit the raw text for insertion
  emit insertKanjiRequested(text);
}

//-------------------------------------------------------------------
//  Clear the info panel
//-------------------------------------------------------------------
void KanjiInfo::clear() {
  m_charLabel->setText(QString::fromUtf8("—"));
  m_typeLabel->setText(QString());
  m_jisLabel->setText(QString::fromUtf8("—"));
  m_sjisLabel->setText(QString::fromUtf8("—"));
  m_unicodeLabel->setText(QString::fromUtf8("—"));
  m_bushuLabel->setText(QString::fromUtf8("—"));
  m_strokesLabel->setText(QString::fromUtf8("—"));
  m_gradeLabel->setText(QString::fromUtf8("—"));
  m_nelsonLabel->setText(QString::fromUtf8("—"));
  m_halpernLabel->setText(QString::fromUtf8("—"));
  m_skipLabel->setText(QString::fromUtf8("—"));
  m_morohashiLabel->setText(QString::fromUtf8("—"));
  m_spahnLabel->setText(QString::fromUtf8("—"));
  m_fourCornersLabel->setText(QString::fromUtf8("—"));
  m_freqLabel->setText(QString::fromUtf8("—"));
  m_readingsList->clear();
  m_hintLabel->setVisible(true);
}
