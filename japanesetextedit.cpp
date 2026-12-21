#include "japanesetextedit.h"
#include "candidatewindow.h"
#include "dictionary.h"
#include "kanainput.h"
#include <QApplication>
#include <QClipboard>
#include <QFontMetrics>
#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>
#include <QScrollBar>
#include <QStringList>

//===================================================================
//
//  JapaneseTextEdit Implementation
//
//===================================================================

JapaneseTextEdit::JapaneseTextEdit(QWidget *parent)
    : QWidget(parent), m_firstParagraph(nullptr), m_lastParagraph(nullptr),
      m_hasSelection(false), m_selecting(false), m_inputMode(MODE_ASCII),
      m_charWidth(12), m_charHeight(16), m_lineSpacing(4),
      m_cursorVisible(true), m_scrollX(0), m_scrollY(0), m_cursorTimerId(0),
      m_preeditCursorPos(0), m_selectedCandidate(0),
      m_conversionState(STATE_INPUT) {
  // Set widget properties
  setFocusPolicy(Qt::StrongFocus);
  setAttribute(Qt::WA_InputMethodEnabled);
  setMouseTracking(false);

  // Initialize built-in fallback dictionary
  m_ownedDictionary = new Dictionary();
  m_dictionary = m_ownedDictionary;

  // Initialize undo stack
  m_undoStack = new UndoStack(this);
  connect(m_undoStack, &UndoStack::canUndoChanged, this,
          &JapaneseTextEdit::undoAvailable);
  connect(m_undoStack, &UndoStack::canRedoChanged, this,
          &JapaneseTextEdit::redoAvailable);
  connect(m_undoStack, &UndoStack::cleanChanged, this,
          [this](bool clean) { emit modificationChanged(!clean); });

  // Create candidate window
  m_candidateWin = new CandidateWindow(this);
  m_candidateWin->hide();
  connect(m_candidateWin, &CandidateWindow::candidateSelected, this,
          &JapaneseTextEdit::onCandidateSelected);
  connect(m_candidateWin, &CandidateWindow::selectionCancelled, this,
          &JapaneseTextEdit::onCandidateCancelled);

  // Set default font
  m_font = QFont("Monospace", 12);
  updateCharMetrics();

  // Create scroll bars
  m_verticalScrollBar = new QScrollBar(Qt::Vertical, this);
  m_horizontalScrollBar = new QScrollBar(Qt::Horizontal, this);

  connect(m_verticalScrollBar, &QScrollBar::valueChanged, this,
          &JapaneseTextEdit::handleVerticalScroll);
  connect(m_horizontalScrollBar, &QScrollBar::valueChanged, this,
          &JapaneseTextEdit::handleHorizontalScroll);

  // Initialize document
  initializeDocument();

  // Start cursor blink timer
  m_cursorTimerId = startTimer(500); // Blink every 500ms
}

/**
 * @brief Destructor
 */
JapaneseTextEdit::~JapaneseTextEdit() {
  if (m_cursorTimerId) {
    killTimer(m_cursorTimerId);
  }

  // Clean up undo stack, owned fallback dictionary and candidate window
  delete m_undoStack;
  delete m_ownedDictionary;
  m_ownedDictionary = nullptr;
  m_dictionary = nullptr;
  delete m_candidateWin;

  deleteDocument();
}

/**
 * @brief Initialize an empty document
 */
void JapaneseTextEdit::initializeDocument() {
  deleteDocument();

  m_firstParagraph = new Paragraph();
  m_lastParagraph = m_firstParagraph;

  m_cursor.setParagraph(m_firstParagraph);
  m_hasSelection = false;
}

/**
 * @brief Delete all document content
 */
void JapaneseTextEdit::deleteDocument() {
  Paragraph *para = m_firstParagraph;
  while (para) {
    Paragraph *next = para->next();
    delete para;
    para = next;
  }
  m_firstParagraph = nullptr;
  m_lastParagraph = nullptr;
}

/**
 * @brief Clear all text
 */
void JapaneseTextEdit::clear() {
  m_conversionState = STATE_INPUT;
  m_conversionBuffer.clear();
  m_romajiBuffer.clear();
  m_kanaBuffer.clear();
  m_preeditString.clear();
  m_candidates.clear();
  if (m_candidateWin) {
    m_candidateWin->hideCandidates();
  }
  if (m_undoStack) {
    m_undoStack->clear();
  }
  initializeDocument();
  update();
  emit textChanged();
  emit cursorPositionChanged();
}

/**
 * @brief Check if document is empty
 */
bool JapaneseTextEdit::isEmpty() const {
  if (!m_firstParagraph)
    return true;
  if (m_firstParagraph->next())
    return false; // Multiple paragraphs
  return m_firstParagraph->length() == 0;
}

/**
 * @brief Get all text as plain QString
 */
QString JapaneseTextEdit::toPlainText() const {
  QString result;
  Paragraph *para = m_firstParagraph;
  while (para) {
    result += para->getText();
    if (para->next()) {
      result += "\n";
    }
    para = para->next();
  }
  return result;
}

/**
 * @brief Set text content
 */
void JapaneseTextEdit::setPlainText(const QString &text) {
  clear();

  if (text.isEmpty()) {
    return;
  }

  // Split into paragraphs
  QStringList paragraphs = text.split('\n');

  bool firstPara = true;
  for (const QString &paraText : paragraphs) {
    Paragraph *para = firstPara ? m_firstParagraph : new Paragraph();

    // Add characters to paragraph
    for (int i = 0; i < paraText.length(); i++) {
      para->addChar(paraText.at(i).unicode());
    }

    if (!firstPara) {
      // Link paragraph
      para->m_prev = m_lastParagraph;
      m_lastParagraph->m_next = para;
      m_lastParagraph = para;
    }

    firstPara = false;
  }

  // Format all paragraphs
  formatAllParagraphs();

  // Reset cursor
  m_cursor.setParagraph(m_firstParagraph);
  if (m_undoStack) {
    m_undoStack->clear();
  }

  update();
  emit textChanged();
  emit cursorPositionChanged();
}

/**
 * @brief Load file into editor
 */
bool JapaneseTextEdit::loadFromFile(const QString &filename) {
  QString content;
  FileManager::FileType fileType;

  if (!m_fileManager.loadFile(filename, content, fileType)) {
    return false;
  }

  setPlainText(content);
  m_filename = filename;
  return true;
}

/**
 * @brief Save editor content to file
 */
bool JapaneseTextEdit::saveToFile(const QString &filename,
                                  FileManager::FileType type) {
  QString content = toPlainText();

  if (!m_fileManager.saveFile(filename, content, type)) {
    return false;
  }

  m_filename = filename;
  return true;
}

/**
 * @brief Set input mode
 */
void JapaneseTextEdit::setInputMode(InputMode mode) {
  if (m_inputMode != mode) {
    m_inputMode = mode;
    emit inputModeChanged(mode);
  }
}

/**
 * @brief Get input mode name as string
 */
QString JapaneseTextEdit::inputModeName() const {
  switch (m_inputMode) {
  case MODE_KANJI:
    return tr("Kanji");
  case MODE_ASCII:
    return tr("ASCII");
  case MODE_JASCII:
    return tr("JASCII");
  default:
    return tr("Unknown");
  }
}

/**
 * @brief Set cursor position
 */
void JapaneseTextEdit::setCursorPosition(const Position &pos) {
  m_cursor = pos;
  m_cursor.normalize();
  ensureCursorVisible();
  update();
  emit cursorPositionChanged();
}

/**
 * @brief Get selected text (supports multi-paragraph selection)
 */
QString JapaneseTextEdit::selectedText() const {
  if (!m_hasSelection)
    return QString();

  Position start =
      m_selectionStart < m_selectionEnd ? m_selectionStart : m_selectionEnd;
  Position end =
      m_selectionStart < m_selectionEnd ? m_selectionEnd : m_selectionStart;

  if (start.paragraph() == end.paragraph()) {
    // Single paragraph selection
    Paragraph *para = start.paragraph();
    int s = start.position();
    int e = end.position();
    QString result;
    for (int i = s; i < e; i++) {
      result += QChar(para->charAt(i));
    }
    return result;
  }

  // Multi-paragraph selection
  QString result;

  // Text from start paragraph (start pos to end)
  Paragraph *para = start.paragraph();
  for (int i = start.position(); i < para->length(); i++) {
    result += QChar(para->charAt(i));
  }
  result += '\n';

  // Intermediate paragraphs (full text)
  para = para->next();
  while (para && para != end.paragraph()) {
    result += para->getText();
    result += '\n';
    para = para->next();
  }

  // Text from end paragraph (beginning to end pos)
  if (para) {
    for (int i = 0; i < end.position(); i++) {
      result += QChar(para->charAt(i));
    }
  }

  return result;
}

/**
 * @brief Clear selection
 */
void JapaneseTextEdit::clearSelection() {
  if (m_hasSelection) {
    m_hasSelection = false;
    update();
    emit selectionChanged();
  }
}

/**
 * @brief Set text font
 */
void JapaneseTextEdit::setTextFont(const QFont &font) {
  m_font = font;
  updateCharMetrics();
  formatAllParagraphs();
  update();
}

/**
 * @brief Update character metrics from current font
 */
void JapaneseTextEdit::updateCharMetrics() {
  QFontMetrics metrics(m_font);
  m_charWidth = metrics.averageCharWidth();
  m_charHeight = metrics.height();
  m_lineSpacing = metrics.lineSpacing() - m_charHeight;
}

/**
 * @brief Format all paragraphs for display
 */
void JapaneseTextEdit::formatAllParagraphs() {
  Paragraph *para = m_firstParagraph;
  while (para) {
    para->format(this, m_charWidth, m_charHeight);
    para = para->next();
  }
  updateScrollBars();
}

/**
 * @brief Paint event - render the document
 */
void JapaneseTextEdit::paintEvent(QPaintEvent *event) {
  QPainter painter(this);
  painter.setFont(m_font);

  // Fill background
  painter.fillRect(rect(), Qt::white);

  // Calculate visible area
  int y = -m_scrollY;

  // Draw paragraphs
  Paragraph *para = m_firstParagraph;
  while (para) {
    drawParagraph(painter, para, y);
    para = para->next();

    // Stop if we've gone past the visible area
    if (y > height())
      break;
  }

  // Draw selection
  if (m_hasSelection) {
    drawSelection(painter);
  }

  // Draw cursor
  if (hasFocus() && m_cursorVisible) {
    drawCursor(painter);
  }

  // Draw preedit text (romaji composition)
  if (!m_preeditString.isEmpty() && hasFocus()) {
    QPoint cursorPoint = pointFromPosition(m_cursor);
    cursorPoint.setY(cursorPoint.y() - m_scrollY);
    cursorPoint.setX(cursorPoint.x() - m_scrollX);

    // Draw preedit text with underline
    painter.setPen(Qt::black);
    painter.drawText(cursorPoint.x(), cursorPoint.y() + m_charHeight - 4,
                     m_preeditString);

    // Draw underline to indicate it's temporary
    int textWidth = painter.fontMetrics().horizontalAdvance(m_preeditString);
    painter.drawLine(cursorPoint.x(), cursorPoint.y() + m_charHeight,
                     cursorPoint.x() + textWidth,
                     cursorPoint.y() + m_charHeight);
  }
}

/**
 * @brief Draw a single paragraph
 */
void JapaneseTextEdit::drawParagraph(QPainter &painter, Paragraph *para,
                                     int &y) {
  if (!para)
    return;

  Line *line = para->firstLine();
  while (line) {
    drawLine(painter, para, line, -m_scrollX, y);
    y += m_charHeight + m_lineSpacing;
    line = line->next;
  }
}

/**
 * @brief Draw a single line of text
 */
void JapaneseTextEdit::drawLine(QPainter &painter, Paragraph *para, Line *line,
                                int x, int y) {
  if (!line || !para)
    return;

  // Apply indentation
  int indent = para->calculateLineStart(line, m_charWidth);
  x += indent;

  // Draw characters
  QString lineText;
  for (int i = 0; i < line->length; i++) {
    ushort ch = para->charAt(line->first + i);
    if (ch != '\n' && ch != '\r') {
      lineText += QChar(ch);
    }
  }

  if (!lineText.isEmpty()) {
    painter.drawText(x, y + m_charHeight - 4, lineText);
  }
}

/**
 * @brief Draw cursor
 */
void JapaneseTextEdit::drawCursor(QPainter &painter) {
  QPoint cursorPoint = pointFromPosition(m_cursor);
  cursorPoint.setY(cursorPoint.y() - m_scrollY);
  cursorPoint.setX(cursorPoint.x() - m_scrollX);

  painter.setPen(Qt::black);
  painter.drawLine(cursorPoint.x(), cursorPoint.y(), cursorPoint.x(),
                   cursorPoint.y() + m_charHeight);
}

/**
 * @brief Draw selection highlighting (supports multi-paragraph selection)
 */
void JapaneseTextEdit::drawSelection(QPainter &painter) {
  if (!m_hasSelection)
    return;

  Position start =
      m_selectionStart < m_selectionEnd ? m_selectionStart : m_selectionEnd;
  Position end =
      m_selectionStart < m_selectionEnd ? m_selectionEnd : m_selectionStart;

  QColor selColor(173, 216, 230, 128);
  int viewWidth = width();

  // Iterate through paragraphs and lines, painting highlight per-line
  int y = -m_scrollY;
  Paragraph *para = m_firstParagraph;

  while (para) {
    Line *line = para->firstLine();
    while (line) {
      int lineY = y;
      int lineH = m_charHeight + m_lineSpacing;

      // Determine if this line overlaps with the selection
      Position lineStart(para, line, line->first);
      Position lineEnd(para, line, line->first + line->length);

      if (lineEnd >= start && lineStart <= end) {
        // This line is (partially) selected
        int hlStartX, hlEndX;
        int indent = para->calculateLineStart(line, m_charWidth);

        if (lineStart >= start) {
          hlStartX = indent - m_scrollX;
        } else {
          // Selection starts within this line
          int charsIn = start.position() - line->first;
          hlStartX = indent + charsIn * m_charWidth - m_scrollX;
        }

        if (lineEnd <= end) {
          // Selection extends past this line — highlight to right edge
          hlEndX = viewWidth;
        } else {
          // Selection ends within this line
          int charsIn = end.position() - line->first;
          hlEndX = indent + charsIn * m_charWidth - m_scrollX;
        }

        if (hlEndX > hlStartX) {
          painter.fillRect(
              QRect(hlStartX, lineY, hlEndX - hlStartX, m_charHeight),
              selColor);
        }
      }

      y += lineH;
      line = line->next;
    }
    para = para->next();
  }
}

/**
 * @brief Convert position to screen coordinates
 */
QPoint JapaneseTextEdit::pointFromPosition(const Position &pos) const {
  if (!pos.isValid())
    return QPoint(0, 0);

  int x = 0;
  int y = 0;

  // Calculate Y position by counting paragraphs and lines
  Paragraph *para = m_firstParagraph;
  while (para && para != pos.paragraph()) {
    Line *line = para->firstLine();
    while (line) {
      y += m_charHeight + m_lineSpacing;
      line = line->next;
    }
    para = para->next();
  }

  if (para) {
    // Count lines up to cursor line
    Line *line = para->firstLine();
    while (line && line != pos.line()) {
      y += m_charHeight + m_lineSpacing;
      line = line->next;
    }

    // Calculate X position
    if (line) {
      x = para->calculateLineStart(line, m_charWidth);
      int charsFromLineStart = pos.position() - line->first;
      x += charsFromLineStart * m_charWidth;
    }
  }

  return QPoint(x, y);
}

/**
 * @brief Convert screen coordinates to position
 */
Position JapaneseTextEdit::positionFromPoint(const QPoint &point) {
  int adjustedX = point.x() + m_scrollX;
  int adjustedY = point.y() + m_scrollY;

  int currentY = 0;
  Paragraph *para = m_firstParagraph;

  while (para) {
    Line *line = para->firstLine();
    while (line) {
      int lineBottom = currentY + m_charHeight + m_lineSpacing;

      if (adjustedY >= currentY && adjustedY < lineBottom) {
        // Found the line, now find character position
        int lineX = para->calculateLineStart(line, m_charWidth);
        int relativeX = adjustedX - lineX;
        int charPos = relativeX / m_charWidth;

        // Clamp to line length
        if (charPos < 0)
          charPos = 0;
        if (charPos > line->length)
          charPos = line->length;

        return Position(para, line, line->first + charPos);
      }

      currentY = lineBottom;
      line = line->next;
    }
    para = para->next();
  }

  // Default to end of document
  if (m_lastParagraph) {
    return Position(m_lastParagraph, m_lastParagraph->lastLine(),
                    m_lastParagraph->length());
  }

  return Position();
}

/**
 * @brief Ensure cursor is visible by scrolling if necessary
 */
void JapaneseTextEdit::ensureCursorVisible() {
  QPoint cursorPoint = pointFromPosition(m_cursor);

  // Vertical scrolling
  int viewTop = m_scrollY;
  int viewBottom = m_scrollY + height();

  if (cursorPoint.y() < viewTop) {
    m_scrollY = cursorPoint.y();
    m_verticalScrollBar->setValue(m_scrollY);
  } else if (cursorPoint.y() + m_charHeight > viewBottom) {
    m_scrollY = cursorPoint.y() + m_charHeight - height();
    m_verticalScrollBar->setValue(m_scrollY);
  }

  // Horizontal scrolling
  int viewLeft = m_scrollX;
  int viewRight = m_scrollX + width();

  if (cursorPoint.x() < viewLeft) {
    m_scrollX = cursorPoint.x();
    m_horizontalScrollBar->setValue(m_scrollX);
  } else if (cursorPoint.x() + m_charWidth > viewRight) {
    m_scrollX = cursorPoint.x() + m_charWidth - width();
    m_horizontalScrollBar->setValue(m_scrollX);
  }
}

/**
 * @brief Key press event handler
 */
void JapaneseTextEdit::keyPressEvent(QKeyEvent *event) {
  //---------------------------------------------------------------
  //  Handle keys while a kanji conversion is active (STATE_CONVERTING).
  //  In this state the converted text is selected in the document
  //  and the candidate window is visible.
  //---------------------------------------------------------------
  if (m_conversionState == STATE_CONVERTING) {
    switch (event->key()) {
    case Qt::Key_Space:
    case Qt::Key_Right:
      // Cycle to next candidate
      if (!m_candidates.isEmpty()) {
        m_selectedCandidate = (m_selectedCandidate + 1) % m_candidates.size();
        selectKanjiCandidate(m_selectedCandidate);
      }
      return;
    case Qt::Key_Left:
      // Cycle to previous candidate
      if (!m_candidates.isEmpty()) {
        m_selectedCandidate = (m_selectedCandidate - 1 + m_candidates.size()) % m_candidates.size();
        selectKanjiCandidate(m_selectedCandidate);
      }
      return;
    case Qt::Key_Return:
    case Qt::Key_Enter:
      // Accept current conversion
      commitKanjiConversion();
      ensureCursorVisible();
      update();
      emit cursorPositionChanged();
      return;
    case Qt::Key_Escape:
      // Cancel conversion — revert to original kana
      cancelKanjiConversion();
      ensureCursorVisible();
      update();
      return;
    default:
      // Any other key commits conversion first, then falls through
      commitKanjiConversion();
      break; // Fall through to normal key handling below
    }
  }

  // Handle special keys for Japanese input first
  if (m_inputMode == MODE_KANJI || m_inputMode == MODE_JASCII) {
    // Space triggers conversion (romaji buffer or direct kana buffer)
    if (event->key() == Qt::Key_Space &&
        (!m_romajiBuffer.isEmpty() || !m_kanaBuffer.isEmpty())) {
      convertRomajiToKana();
      ensureCursorVisible();
      update();
      emit cursorPositionChanged();
      return;
    }

    // Escape cancels composition
    if (event->key() == Qt::Key_Escape) {
      cancelComposition();
      ensureCursorVisible();
      update();
      return;
    }

    // Enter commits composition and creates new paragraph
    if (event->key() == Qt::Key_Return || event->key() == Qt::Key_Enter) {
      if (!m_romajiBuffer.isEmpty() || !m_kanaBuffer.isEmpty()) {
        // Convert and commit current input first
        convertRomajiToKana();
      }
      if (m_conversionState == STATE_CONVERTING) {
        commitKanjiConversion();
      }
      if (m_hasSelection) {
        deleteSelection();
      }
      splitParagraph();
      ensureCursorVisible();
      update();
      emit cursorPositionChanged();
      return;
    }
  }

  bool shiftHeld = event->modifiers() & Qt::ShiftModifier;

  switch (event->key()) {
  case Qt::Key_Left:
  case Qt::Key_Right:
  case Qt::Key_Up:
  case Qt::Key_Down:
  case Qt::Key_Home:
  case Qt::Key_End: {
    // Navigation keys: handle Shift+selection
    if (shiftHeld) {
      if (!m_hasSelection) {
        m_selectionStart = m_cursor;
      }
    } else if (m_hasSelection) {
      // Collapse selection: standard editor behavior
      // Left/Up/Home → cursor goes to selection start
      // Right/Down/End → cursor goes to selection end
      Position selStart =
          m_selectionStart < m_selectionEnd ? m_selectionStart : m_selectionEnd;
      Position selEnd =
          m_selectionStart < m_selectionEnd ? m_selectionEnd : m_selectionStart;

      switch (event->key()) {
      case Qt::Key_Left:
      case Qt::Key_Home:
        m_cursor = selStart;
        break;
      case Qt::Key_Right:
      case Qt::Key_End:
        m_cursor = selEnd;
        break;
      case Qt::Key_Up:
        m_cursor = selStart;
        m_cursor.moveUp(m_charWidth);
        break;
      case Qt::Key_Down:
        m_cursor = selEnd;
        m_cursor.moveDown(m_charWidth);
        break;
      default:
        break;
      }

      clearSelection();
      break; // Skip the normal navigation below
    }

    // Perform the navigation (only reached when Shift is held, or no prior
    // selection)
    switch (event->key()) {
    case Qt::Key_Left:
      m_cursor.moveLeft();
      break;
    case Qt::Key_Right:
      m_cursor.moveRight();
      break;
    case Qt::Key_Up:
      m_cursor.moveUp(m_charWidth);
      break;
    case Qt::Key_Down:
      m_cursor.moveDown(m_charWidth);
      break;
    case Qt::Key_Home:
      if (event->modifiers() & Qt::ControlModifier) {
        m_cursor.moveToDocumentStart();
      } else {
        m_cursor.moveToLineStart();
      }
      break;
    case Qt::Key_End:
      if (event->modifiers() & Qt::ControlModifier) {
        m_cursor.moveToDocumentEnd();
      } else {
        m_cursor.moveToLineEnd();
      }
      break;
    default:
      break;
    }

    // Update selection if Shift is held
    if (shiftHeld) {
      m_selectionEnd = m_cursor;
      if (m_selectionStart != m_selectionEnd) {
        m_hasSelection = true;
        emit selectionChanged();
      } else {
        clearSelection();
      }
    }
    break;
  }

  case Qt::Key_Backspace:
    // In Japanese mode, backspace removes input buffer first
    if ((m_inputMode == MODE_KANJI || m_inputMode == MODE_JASCII) &&
        (!m_romajiBuffer.isEmpty() || !m_kanaBuffer.isEmpty())) {
      if (!m_romajiBuffer.isEmpty()) {
        m_romajiBuffer.chop(1);
      } else {
        m_kanaBuffer.chop(1);
      }
      m_preeditString = m_kanaBuffer + m_romajiBuffer;
      update();
      return;
    }
    if (m_hasSelection) {
      deleteSelection();
    } else {
      deleteCharacterBackward();
    }
    break;

  case Qt::Key_Delete:
    if (m_hasSelection) {
      deleteSelection();
    } else {
      deleteCharacterForward();
    }
    break;

  case Qt::Key_Return:
  case Qt::Key_Enter:
    // Already handled above for Japanese modes
    if (m_inputMode == MODE_ASCII) {
      if (m_hasSelection) {
        deleteSelection();
      }
      splitParagraph();
    }
    break;

  default:
    // Handle regular character input
    if (!event->text().isEmpty()) {
      QString text = event->text();

      // In Kanji or JASCII mode, accumulate romaji
      if (m_inputMode == MODE_KANJI || m_inputMode == MODE_JASCII) {
        for (int i = 0; i < text.length(); i++) {
          QChar ch = text.at(i);
          if (isKana(ch)) {
            // Direct kana input — accumulate in kana buffer
            // If there was pending romaji, convert it first
            if (!m_romajiBuffer.isEmpty()) {
              QString converted;
              if (m_inputMode == MODE_KANJI) {
                converted = KanaInput::convertToHiragana(m_romajiBuffer, false);
              } else {
                converted = KanaInput::convertToKatakana(m_romajiBuffer, false);
              }
              m_kanaBuffer += converted;
              m_romajiBuffer.clear();
            }
            m_kanaBuffer += ch;
            m_preeditString = m_kanaBuffer;
          } else if (ch.isLetterOrNumber() || ch == '-' || ch == '\'') {
            // ASCII romaji input
            m_romajiBuffer += ch.toLower();
            m_preeditString = m_kanaBuffer + m_romajiBuffer;
          }
        }
      } else {
        // ASCII mode - delete selection first, then insert
        if (m_hasSelection) {
          deleteSelection();
        }
        for (int i = 0; i < text.length(); i++) {
          insertCharacter(text.at(i).unicode());
        }
      }
    }
    break;
  }

  ensureCursorVisible();
  update();
  emit cursorPositionChanged();
}

/**
 * @brief Insert a character at cursor position
 */
void JapaneseTextEdit::insertCharacter(ushort ch) {
  if (!m_cursor.isValid())
    return;

  Paragraph *para = m_cursor.paragraph();
  if (para) {
    // Push undo command for insertion
    InsertTextCommand *cmd =
        new InsertTextCommand(para, m_cursor.position(), QString(QChar(ch)));
    m_undoStack->push(cmd);

    m_cursor.moveRight();
    para->format(this, m_charWidth, m_charHeight);
    emit textChanged();
  }
}

/**
 * @brief Delete character before cursor
 */
void JapaneseTextEdit::deleteCharacterBackward() {
  if (!m_cursor.isValid())
    return;

  if (m_cursor.position() > 0) {
    Paragraph *para = m_cursor.paragraph();
    if (para) {
      // Push undo command for deletion (backspace: delete before cursor)
      DeleteTextCommand *cmd =
          new DeleteTextCommand(para, m_cursor.position() - 1, 1);
      m_undoStack->push(cmd);

      m_cursor.moveLeft();
      para->format(this, m_charWidth, m_charHeight);
      emit textChanged();
    }
  } else {
    // At start of paragraph — merge with previous paragraph
    Paragraph *para = m_cursor.paragraph();
    if (para && para->prev()) {
      Paragraph *prevPara = para->prev();
      int mergePos = prevPara->length();

      MergeParagraphCommand *cmd = new MergeParagraphCommand(
          prevPara, para, &m_firstParagraph, &m_lastParagraph);
      m_undoStack->push(cmd);

      // Move cursor to the merge point in the (now expanded) previous paragraph
      m_cursor.set(prevPara, nullptr, mergePos);
      m_cursor.normalize();
      formatAllParagraphs();
      emit textChanged();
    }
  }
}

/**
 * @brief Delete character at cursor
 */
void JapaneseTextEdit::deleteCharacterForward() {
  if (!m_cursor.isValid())
    return;

  Paragraph *para = m_cursor.paragraph();
  if (para && m_cursor.position() < para->length()) {
    // Push undo command for deletion (delete: delete at cursor)
    DeleteTextCommand *cmd =
        new DeleteTextCommand(para, m_cursor.position(), 1);
    m_undoStack->push(cmd);

    para->format(this, m_charWidth, m_charHeight);
    emit textChanged();
  } else if (para && para->next()) {
    // At end of paragraph — merge next paragraph into current
    MergeParagraphCommand *cmd = new MergeParagraphCommand(
        para, para->next(), &m_firstParagraph, &m_lastParagraph);
    m_undoStack->push(cmd);

    formatAllParagraphs();
    emit textChanged();
  }
}

/**
 * @brief Split paragraph at cursor position, creating a new paragraph
 */
void JapaneseTextEdit::splitParagraph() {
  if (!m_cursor.isValid())
    return;

  Paragraph *para = m_cursor.paragraph();
  if (!para)
    return;

  SplitParagraphCommand *cmd = new SplitParagraphCommand(
      para, m_cursor.position(), &m_firstParagraph, &m_lastParagraph);
  m_undoStack->push(cmd);

  // Format all paragraphs (both old and new need formatting)
  formatAllParagraphs();

  // Move cursor to start of new paragraph
  Paragraph *newPara = cmd->newParagraph();
  m_cursor.set(newPara, newPara->firstLine(), 0);

  emit textChanged();
}

/**
 * @brief Mouse press event handler
 */
void JapaneseTextEdit::mousePressEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    Position pos = positionFromPoint(event->pos());
    m_cursor = pos;
    m_selectionStart = pos;
    m_selecting = true;
    clearSelection();
    update();
    emit cursorPositionChanged();
  }
}

/**
 * @brief Mouse move event handler
 */
void JapaneseTextEdit::mouseMoveEvent(QMouseEvent *event) {
  if (m_selecting) {
    m_selectionEnd = positionFromPoint(event->pos());
    m_hasSelection = true;
    update();
    emit selectionChanged();
  }
}

/**
 * @brief Mouse release event handler
 */
void JapaneseTextEdit::mouseReleaseEvent(QMouseEvent *event) {
  if (event->button() == Qt::LeftButton) {
    m_selecting = false;
    if (m_selectionStart == m_selectionEnd) {
      clearSelection();
    }
  }
}

/**
 * @brief Resize event handler
 */
void JapaneseTextEdit::resizeEvent(QResizeEvent *event) {
  QWidget::resizeEvent(event);

  // Reposition scroll bars
  int scrollBarWidth = m_verticalScrollBar->sizeHint().width();
  int scrollBarHeight = m_horizontalScrollBar->sizeHint().height();

  m_verticalScrollBar->setGeometry(width() - scrollBarWidth, 0, scrollBarWidth,
                                   height() - scrollBarHeight);
  m_horizontalScrollBar->setGeometry(0, height() - scrollBarHeight,
                                     width() - scrollBarWidth, scrollBarHeight);

  // Reformat paragraphs for new width
  formatAllParagraphs();
  updateScrollBars();
}

/**
 * @brief Focus in event handler
 */
void JapaneseTextEdit::focusInEvent(QFocusEvent *event) {
  QWidget::focusInEvent(event);
  m_cursorVisible = true;
  update();
}

/**
 * @brief Focus out event handler
 */
void JapaneseTextEdit::focusOutEvent(QFocusEvent *event) {
  QWidget::focusOutEvent(event);
  update();
}

//===================================================================
//
//  IME Event Handlers
//
//===================================================================

/**
 * @brief Handle input method events (for IME/Japanese input)
 */
void JapaneseTextEdit::inputMethodEvent(QInputMethodEvent *event) {
  // Get preedit string (composition text)
  const QString &preedit = event->preeditString();

  // Get commit string (finalized text)
  const QString &commit = event->commitString();

  // Handle commit first
  if (!commit.isEmpty()) {
    // Clear any existing preedit/romaji
    m_preeditString.clear();
    m_romajiBuffer.clear();

    // In Kanji mode, if the committed text is kana, route through
    // kanji conversion instead of inserting directly
    if (m_inputMode == MODE_KANJI) {
      bool allKana = true;
      for (const QChar &ch : commit) {
        if (!isKana(ch) && !ch.isSpace()) {
          allKana = false;
          break;
        }
      }
      if (allKana) {
        // Accumulate in kana buffer for conversion
        m_kanaBuffer += commit;
        m_preeditString = m_kanaBuffer;
        update();
        event->accept();
        return;
      }
    }

    m_kanaBuffer.clear();

    // Insert the committed text
    insertText(commit);
    update();
    event->accept();
    return;
  }

  // Handle preedit (composition) text
  if (!preedit.isEmpty()) {
    // System IME is providing preedit - use it directly
    m_preeditString = m_kanaBuffer + preedit;

    // Get cursor position in preedit
    m_preeditCursorPos = 0;
    for (const QInputMethodEvent::Attribute &attr : event->attributes()) {
      if (attr.type == QInputMethodEvent::Cursor) {
        m_preeditCursorPos = attr.start;
      }
    }

    update();
    event->accept();
  } else if (preedit.isEmpty() && m_preeditString.isEmpty()) {
    // No preedit - composition ended without commit
    // This might mean user pressed Escape
    m_romajiBuffer.clear();
    m_kanaBuffer.clear();
    update();
    event->accept();
  }
}

/**
 * @brief Provide information to input method
 */
QVariant JapaneseTextEdit::inputMethodQuery(Qt::InputMethodQuery query) const {
  switch (query) {
  case Qt::ImCursorRectangle: {
    // Return cursor rectangle for IME window positioning
    QPoint cursorPoint = pointFromPosition(m_cursor);
    QRect cursorRect(cursorPoint.x(), cursorPoint.y(), 2, m_charHeight);
    return cursorRect;
  }

  case Qt::ImFont:
    return m_font;

  case Qt::ImCursorPosition:
    return m_cursor.position();

  case Qt::ImSurroundingText: {
    // Return surrounding text for context-aware input
    if (m_cursor.paragraph()) {
      return m_cursor.paragraph()->getText();
    }
    return QString();
  }

  case Qt::ImCurrentSelection:
    return selectedText();

  case Qt::ImEnabled:
    return true;

  default:
    return QWidget::inputMethodQuery(query);
  }
}

//===================================================================
//
//  Romaji Conversion Methods
//
//===================================================================

/**
 * @brief Convert accumulated romaji/kana to kana and start kanji conversion
 *
 * Handles two input paths:
 * 1. Romaji buffer — convert romaji to hiragana/katakana first
 * 2. Kana buffer — already has kana characters from direct input
 * Both paths merge into a single kana string for kanji conversion.
 */
void JapaneseTextEdit::convertRomajiToKana() {
  if (m_romajiBuffer.isEmpty() && m_kanaBuffer.isEmpty()) {
    return;
  }

  QString converted;

  // Convert based on current input mode
  if (m_inputMode == MODE_KANJI) {
    // Convert any pending romaji to hiragana
    if (!m_romajiBuffer.isEmpty()) {
      converted = KanaInput::convertToHiragana(m_romajiBuffer, false);
    }

    // Prepend any directly-typed kana (convert katakana to hiragana for lookup)
    if (!m_kanaBuffer.isEmpty()) {
      converted = katakanaToHiragana(m_kanaBuffer) + converted;
    }

    // Clear preedit before conversion
    m_preeditString.clear();
    m_romajiBuffer.clear();
    m_kanaBuffer.clear();

    // Start kanji conversion (will look up candidates)
    startKanjiConversion(converted);

  } else if (m_inputMode == MODE_JASCII) {
    // JASCII mode -> katakana (no kanji conversion)
    if (!m_romajiBuffer.isEmpty()) {
      converted = KanaInput::convertToKatakana(m_romajiBuffer, false);
    }

    // Prepend any directly-typed kana
    if (!m_kanaBuffer.isEmpty()) {
      converted = m_kanaBuffer + converted;
    }

    // Insert katakana directly (no kanji conversion for katakana)
    if (!converted.isEmpty()) {
      insertText(converted);
    }

    // Clear buffers
    m_romajiBuffer.clear();
    m_kanaBuffer.clear();
    m_preeditString.clear();
  }
}

/**
 * @brief Commit current preedit text
 */
void JapaneseTextEdit::commitComposition() {
  if (!m_preeditString.isEmpty()) {
    insertText(m_preeditString);
    m_preeditString.clear();
  }

  m_romajiBuffer.clear();
  m_kanaBuffer.clear();
  update();
}

/**
 * @brief Cancel current composition
 */
void JapaneseTextEdit::cancelComposition() {
  m_romajiBuffer.clear();
  m_kanaBuffer.clear();
  m_preeditString.clear();
  update();
}

/**
 * @brief Update display of preedit text
 */
void JapaneseTextEdit::updatePreeditDisplay() {
  // Preedit display is handled in paintEvent
  update();
}

//===================================================================
//
//  Edit Operations
//
//===================================================================

/**
 * @brief Timer event for cursor blinking
 */
void JapaneseTextEdit::timerEvent(QTimerEvent *event) {
  if (event->timerId() == m_cursorTimerId) {
    m_cursorVisible = !m_cursorVisible;
    update();
  }
}

/**
 * @brief Handle vertical scroll bar movement
 */
void JapaneseTextEdit::handleVerticalScroll(int value) {
  m_scrollY = value;
  update();
}

/**
 * @brief Handle horizontal scroll bar movement
 */
void JapaneseTextEdit::handleHorizontalScroll(int value) {
  m_scrollX = value;
  update();
}

/**
 * @brief Update scroll bar ranges and positions
 */
void JapaneseTextEdit::updateScrollBars() {
  // Calculate total document height
  int totalHeight = 0;
  Paragraph *para = m_firstParagraph;
  while (para) {
    Line *line = para->firstLine();
    while (line) {
      totalHeight += m_charHeight + m_lineSpacing;
      line = line->next;
    }
    para = para->next();
  }

  // Update vertical scroll bar
  m_verticalScrollBar->setRange(0, qMax(0, totalHeight - height()));
  m_verticalScrollBar->setPageStep(height());
  m_verticalScrollBar->setVisible(totalHeight > height());

  // Update horizontal scroll bar (simplified - assume max width)
  int maxWidth = width() * 2; // Arbitrary max
  m_horizontalScrollBar->setRange(0, qMax(0, maxWidth - width()));
  m_horizontalScrollBar->setPageStep(width());
  m_horizontalScrollBar->setVisible(false); // Hide for now
}

/**
 * @brief Public wrapper to insert text at cursor (for Kanji Info panel, etc.)
 */
bool JapaneseTextEdit::isModified() const {
  return m_undoStack ? !m_undoStack->isClean() : false;
}

void JapaneseTextEdit::setModified(bool modified) {
  if (!modified && m_undoStack) {
    m_undoStack->setClean();
  }
}

void JapaneseTextEdit::cursorLineColumn(int &line, int &col) const {
  line = 1;
  col = 1;
  if (!m_cursor.isValid()) return;

  Paragraph *target = m_cursor.paragraph();
  Paragraph *p = m_firstParagraph;
  while (p && p != target) {
    ++line;
    p = p->next();
  }
  col = m_cursor.position() + 1;
}

QString JapaneseTextEdit::lookupTextAtCursor() const {
  if (m_hasSelection) {
    QString sel = selectedText().trimmed();
    if (!sel.isEmpty()) return sel;
  }
  if (m_cursor.isValid() && m_cursor.paragraph() && m_cursor.position() > 0) {
    QChar ch(m_cursor.paragraph()->charAt(m_cursor.position() - 1));
    if (!ch.isNull() && !ch.isSpace()) {
      return QString(ch);
    }
  }
  return QString();
}

static QString convertTextByType(const QString &input,
                                 JapaneseTextEdit::ConvertType type) {
  if (input.isEmpty()) return input;

  if (type == JapaneseTextEdit::CONVERT_HIRAGANA ||
      type == JapaneseTextEdit::CONVERT_KATAKANA) {
    const bool toKata = (type == JapaneseTextEdit::CONVERT_KATAKANA);
    QString out;
    out.reserve(input.size());
    QString romajiRun;

    auto flushRomaji = [&]() {
      if (!romajiRun.isEmpty()) {
        out += toKata ? KanaInput::convertToKatakana(romajiRun, false)
                      : KanaInput::convertToHiragana(romajiRun, false);
        romajiRun.clear();
      }
    };

    for (QChar ch : input) {
      ushort u = ch.unicode();
      if ((u >= 'a' && u <= 'z') || (u >= 'A' && u <= 'Z') || u == '-' || u == '\'') {
        romajiRun += ch.toLower();
      } else {
        flushRomaji();
        if (toKata && u >= 0x3041 && u <= 0x3096) {
          out += QChar(u + 0x60);
        } else if (!toKata && u >= 0x30A1 && u <= 0x30F6) {
          out += QChar(u - 0x60);
        } else {
          out += ch;
        }
      }
    }
    flushRomaji();
    return out;
  }

  if (type == JapaneseTextEdit::CONVERT_FULLWIDTH) {
    QString out;
    out.reserve(input.size());
    for (QChar ch : input) {
      ushort u = ch.unicode();
      if (u == 0x20) {
        out += QChar(0x3000);
      } else if (u >= 0x21 && u <= 0x7E) {
        out += QChar(u + 0xFEE0);
      } else {
        out += ch;
      }
    }
    return out;
  }

  // CONVERT_HALFWIDTH
  QString out;
  out.reserve(input.size());
  for (QChar ch : input) {
    ushort u = ch.unicode();
    if (u == 0x3000) {
      out += QChar(' ');
    } else if (u >= 0xFF01 && u <= 0xFF5E) {
      out += QChar(u - 0xFEE0);
    } else {
      out += ch;
    }
  }
  return out;
}

void JapaneseTextEdit::convertSelection(ConvertType type) {
  if (!m_cursor.isValid()) return;

  if (m_hasSelection) {
    QString orig = selectedText();
    QString converted = convertTextByType(orig, type);
    if (converted == orig) return;

    deleteSelection();
    insertText(converted);
    ensureCursorVisible();
    update();
    emit cursorPositionChanged();
    return;
  }

  // No selection: convert character immediately before cursor if present
  Paragraph *para = m_cursor.paragraph();
  int pos = m_cursor.position();
  if (!para || pos <= 0) return;

  QChar orig(para->charAt(pos - 1));
  QString converted = convertTextByType(QString(orig), type);
  if (converted == QString(orig)) return;

  m_selectionStart.set(para, nullptr, pos - 1);
  m_selectionEnd.set(para, nullptr, pos);
  m_hasSelection = true;
  deleteSelection();
  insertText(converted);
  ensureCursorVisible();
  update();
  emit cursorPositionChanged();
}

void JapaneseTextEdit::insertTextAtCursor(const QString &text) {
  if (text.isEmpty()) return;
  if (m_conversionState == STATE_CONVERTING) {
    commitKanjiConversion();
  }
  if (m_hasSelection) {
    deleteSelection();
  }
  insertText(text);
  ensureCursorVisible();
  update();
  emit cursorPositionChanged();
}

/**
 * @brief Insert text string at cursor position (handles multi-line paste)
 */
void JapaneseTextEdit::insertText(const QString &text) {
  if (!m_cursor.isValid() || text.isEmpty())
    return;

  // Simple case: no newlines — insert into current paragraph
  if (!text.contains('\n')) {
    Paragraph *para = m_cursor.paragraph();
    if (para) {
      InsertTextCommand *cmd =
          new InsertTextCommand(para, m_cursor.position(), text);
      m_undoStack->push(cmd);

      for (int i = 0; i < text.length(); i++) {
        m_cursor.moveRight();
      }
      para->format(this, m_charWidth, m_charHeight);
      emit textChanged();
    }
    return;
  }

  // Multi-line text: split into paragraphs
  QStringList lines = text.split('\n');
  CompoundCommand *compound = new CompoundCommand();

  Paragraph *curPara = m_cursor.paragraph();
  int curPos = m_cursor.position();

  // Insert first line segment into current paragraph
  if (!lines[0].isEmpty()) {
    compound->addCommand(new InsertTextCommand(curPara, curPos, lines[0]));
    curPos += lines[0].length();
  }

  // For each subsequent line, split and insert
  for (int i = 1; i < lines.size(); i++) {
    SplitParagraphCommand *splitCmd = new SplitParagraphCommand(
        curPara, curPos, &m_firstParagraph, &m_lastParagraph);
    compound->addCommand(splitCmd);

    // After split, continue inserting into the new paragraph
    curPara = splitCmd->newParagraph();
    curPos = 0;

    if (!lines[i].isEmpty()) {
      compound->addCommand(new InsertTextCommand(curPara, 0, lines[i]));
      curPos = lines[i].length();
    }
  }

  m_undoStack->push(compound);

  // Update cursor to final position
  formatAllParagraphs();
  m_cursor.set(curPara, nullptr, curPos);
  m_cursor.normalize();

  emit textChanged();
}

/**
 * @brief Delete selected text (supports multi-paragraph deletion)
 */
void JapaneseTextEdit::deleteSelection() {
  if (!m_hasSelection)
    return;

  Position start =
      m_selectionStart < m_selectionEnd ? m_selectionStart : m_selectionEnd;
  Position end =
      m_selectionStart < m_selectionEnd ? m_selectionEnd : m_selectionStart;

  if (start.paragraph() == end.paragraph()) {
    // Single paragraph deletion
    Paragraph *para = start.paragraph();
    int s = start.position();
    int e = end.position();
    int len = e - s;

    DeleteTextCommand *cmd = new DeleteTextCommand(para, s, len);
    m_undoStack->push(cmd);

    m_cursor.set(para, nullptr, s);
    m_cursor.normalize();
    para->format(this, m_charWidth, m_charHeight);
    clearSelection();
    emit textChanged();
    return;
  }

  // Multi-paragraph deletion using CompoundCommand
  CompoundCommand *compound = new CompoundCommand();

  Paragraph *startPara = start.paragraph();
  Paragraph *endPara = end.paragraph();
  int startPos = start.position();
  int endPos = end.position();

  // 1. Delete tail of start paragraph (from startPos to end of paragraph)
  int tailLen = startPara->length() - startPos;
  if (tailLen > 0) {
    compound->addCommand(new DeleteTextCommand(startPara, startPos, tailLen));
  }

  // 2. Delete all intermediate paragraphs
  Paragraph *para = startPara->next();
  while (para && para != endPara) {
    Paragraph *next = para->next();
    compound->addCommand(
        new DeleteParagraphCommand(para, &m_firstParagraph, &m_lastParagraph));
    para = next;
  }

  // 3. Delete head of end paragraph (from 0 to endPos)
  if (endPara && endPos > 0) {
    compound->addCommand(new DeleteTextCommand(endPara, 0, endPos));
  }

  // 4. Merge end paragraph content into start paragraph
  if (endPara && endPara != startPara) {
    compound->addCommand(new MergeParagraphCommand(
        startPara, endPara, &m_firstParagraph, &m_lastParagraph));
  }

  m_undoStack->push(compound);

  // Move cursor to deletion point
  m_cursor.set(startPara, nullptr, startPos);
  m_cursor.normalize();

  formatAllParagraphs();
  clearSelection();
  emit textChanged();
}

//===================================================================
//
//  Edit Operations
//
//===================================================================

/**
 * @brief Replace the current dictionary with an external one
 *
 * Used to swap in the full EDICT dictionary after it has been loaded.
 * The previous dictionary is deleted.
 */
void JapaneseTextEdit::setDictionary(KanjiDictionary *dict) {
  m_dictionary = dict ? dict : m_ownedDictionary;
}

/**
 * @brief Undo last operation
 */
void JapaneseTextEdit::undo() {
  if (m_undoStack->canUndo()) {
    m_undoStack->undo();
    formatAllParagraphs();
    update();
    emit textChanged();
  }
}

/**
 * @brief Redo last undone operation
 */
void JapaneseTextEdit::redo() {
  if (m_undoStack->canRedo()) {
    m_undoStack->redo();
    formatAllParagraphs();
    update();
    emit textChanged();
  }
}

/**
 * @brief Check if undo is available
 */
bool JapaneseTextEdit::canUndo() const { return m_undoStack->canUndo(); }

/**
 * @brief Check if redo is available
 */
bool JapaneseTextEdit::canRedo() const { return m_undoStack->canRedo(); }

void JapaneseTextEdit::setUndoLimit(int limit) {
  if (m_undoStack) {
    m_undoStack->setUndoLimit(limit);
  }
}

int JapaneseTextEdit::undoLimit() const {
  return m_undoStack ? m_undoStack->undoLimit() : 0;
}

/**
 * @brief Cut selected text to clipboard
 */
void JapaneseTextEdit::cut() {
  if (m_hasSelection) {
    copy();
    deleteSelection();
  }
}

/**
 * @brief Copy selected text to clipboard
 */
void JapaneseTextEdit::copy() {
  if (m_hasSelection) {
    QString text = selectedText();
    QApplication::clipboard()->setText(text);
  }
}

/**
 * @brief Paste text from clipboard at cursor position
 */
void JapaneseTextEdit::paste() {
  QString text = QApplication::clipboard()->text();
  if (!text.isEmpty()) {
    if (m_hasSelection) {
      deleteSelection();
    }
    insertText(text);
  }
}

/**
 * @brief Select all text in the document
 */
void JapaneseTextEdit::selectAll() {
  if (!m_firstParagraph) {
    return;
  }

  // Set selection from start to end of document
  m_selectionStart.set(m_firstParagraph, m_firstParagraph->firstLine(), 0);
  m_selectionEnd.set(m_lastParagraph, m_lastParagraph->lastLine(),
                     m_lastParagraph->length());
  m_hasSelection = true;

  // Keep cursor at end of selection so subsequent operations work correctly
  m_cursor = m_selectionEnd;

  update();
  emit selectionChanged();
}

//===================================================================
//
//  Kanji Conversion Methods
//
//===================================================================

/**
 * @brief Start kanji conversion for the given kana string
 */
void JapaneseTextEdit::startKanjiConversion(const QString &kana) {
  if (kana.isEmpty() || !m_dictionary) {
    return;
  }

  // Save original kana for cancel/restore
  m_conversionBuffer = kana;

  // Look up candidates in dictionary
  m_candidates = m_dictionary->lookup(kana);

  // Insert the kana into the document first (it becomes visible text)
  insertText(kana);

  if (!m_candidates.isEmpty()) {
    // Set up conversion selection over the just-inserted kana.
    // The cursor is now at the end of the inserted text.
    Paragraph *para = m_cursor.paragraph();
    int endPos = m_cursor.position();
    int startPos = endPos - kana.length();

    m_convertSelStart.set(para, nullptr, startPos);
    m_convertSelStart.normalize();
    m_convertSelEnd.set(para, nullptr, endPos);
    m_convertSelEnd.normalize();

    // Also set up the visual selection so the kana is highlighted
    m_selectionStart = m_convertSelStart;
    m_selectionEnd = m_convertSelEnd;
    m_hasSelection = true;

    m_conversionState = STATE_CONVERTING;
    m_selectedCandidate = 0;

    // Replace the kana with the first candidate using putKanji
    putKanji(m_candidates[0].kanji);

    // Show candidate window & notify Kanji Bar
    showKanjiCandidates();
    emit conversionStarted(kana, m_candidates, 0);
  } else {
    // No candidates found — kana is already inserted, nothing more to do
    m_romajiBuffer.clear();
    m_preeditString.clear();
  }
}

/**
 * @brief Show the candidate selection window
 */
void JapaneseTextEdit::showKanjiCandidates() {
  if (m_candidates.isEmpty() || !m_candidateWin) {
    return;
  }

  // Position candidate window below cursor
  QPoint cursorPoint = mapToGlobal(pointFromPosition(m_cursor));
  cursorPoint.setY(cursorPoint.y() + m_charHeight);

  // Show candidates
  m_candidateWin->showCandidates(m_candidates, cursorPoint);
  m_candidateWin->setFocus();
}

/**
 * @brief Select a kanji candidate by index
 */
void JapaneseTextEdit::selectKanjiCandidate(int index) {
  if (index < 0 || index >= m_candidates.size()) {
    return;
  }

  m_selectedCandidate = index;

  // Replace current conversion selection with the chosen candidate
  const DictionaryEntry &entry = m_candidates[index];
  putKanji(entry.kanji);

  // Update candidate window highlight
  if (m_candidateWin) {
    m_candidateWin->setSelectedIndex(index);
  }

  emit conversionCandidateChanged(index);
  update();
}

/**
 * @brief Accept the current conversion and finalize
 *
 * The text currently in the conversion selection is kept,
 * and the conversion state is cleared.
 */
void JapaneseTextEdit::commitKanjiConversion() {
  QString committed;
  if (m_selectedCandidate >= 0 && m_selectedCandidate < m_candidates.size()) {
    committed = m_candidates[m_selectedCandidate].kanji;
  }

  // Clear conversion selection — keep the text as-is
  clearSelection();

  // Clear conversion state
  m_conversionBuffer.clear();
  m_romajiBuffer.clear();
  m_kanaBuffer.clear();
  m_preeditString.clear();
  m_candidates.clear();
  m_conversionState = STATE_INPUT;

  // Hide candidate window
  if (m_candidateWin) {
    m_candidateWin->hideCandidates();
  }

  emit conversionCommitted(committed);
  update();
}

/**
 * @brief Cancel kanji conversion — revert to original kana
 *
 * Replaces the current conversion selection (which may be kanji)
 * with the original kana string, then clears conversion state.
 */
void JapaneseTextEdit::cancelKanjiConversion() {
  if (m_conversionState == STATE_CONVERTING && !m_conversionBuffer.isEmpty()) {
    // Replace current converted text with original kana
    putKanji(m_conversionBuffer);
  }

  // Clear conversion selection — keep the restored kana
  clearSelection();

  // Clear conversion state
  m_conversionBuffer.clear();
  m_romajiBuffer.clear();
  m_kanaBuffer.clear();
  m_preeditString.clear();
  m_candidates.clear();
  m_conversionState = STATE_INPUT;

  // Hide candidate window
  if (m_candidateWin) {
    m_candidateWin->hideCandidates();
  }

  emit conversionCancelled();
  update();
}

/**
 * @brief Delete the conversion selection and insert replacement text
 *
 * This is the Qt equivalent of JWPXP's JWP_file::put_kanji().
 * It deletes the currently selected conversion region (which contains
 * the old kana or previous kanji candidate), inserts the new text,
 * and sets up a new selection covering the inserted text.
 *
 * @param text The replacement text (kanji candidate or kana)
 */
void JapaneseTextEdit::putKanji(const QString &text) {
  if (text.isEmpty())
    return;

  // Delete the current conversion selection
  if (m_hasSelection) {
    deleteSelection();
  }

  // Insert the new text at the cursor (which is now at the deletion point)
  insertText(text);

  // Set up a new conversion selection covering the inserted text
  Paragraph *para = m_cursor.paragraph();
  int endPos = m_cursor.position();
  int startPos = endPos - text.length();

  m_convertSelStart.set(para, nullptr, startPos);
  m_convertSelStart.normalize();
  m_convertSelEnd.set(para, nullptr, endPos);
  m_convertSelEnd.normalize();

  // Update visual selection
  m_selectionStart = m_convertSelStart;
  m_selectionEnd = m_convertSelEnd;
  m_hasSelection = true;

  emit selectionChanged();
}

/**
 * @brief Slot: Handle candidate selected signal
 */
void JapaneseTextEdit::onCandidateSelected(int index) {
  selectKanjiCandidate(index);
  setFocus(); // Return focus to editor
}

/**
 * @brief Slot: Handle candidate selection cancelled
 */
void JapaneseTextEdit::onCandidateCancelled() {
  cancelKanjiConversion();
  setFocus(); // Return focus to editor
}

void JapaneseTextEdit::selectConversionCandidate(int index) {
  if (m_conversionState == STATE_CONVERTING) {
    selectKanjiCandidate(index);
    setFocus();
  }
}

void JapaneseTextEdit::nextConversionCandidate() {
  if (m_conversionState == STATE_CONVERTING && !m_candidates.isEmpty()) {
    int next = (m_selectedCandidate + 1) % m_candidates.size();
    selectKanjiCandidate(next);
    setFocus();
  }
}

void JapaneseTextEdit::previousConversionCandidate() {
  if (m_conversionState == STATE_CONVERTING && !m_candidates.isEmpty()) {
    int prev = (m_selectedCandidate - 1 + m_candidates.size()) % m_candidates.size();
    selectKanjiCandidate(prev);
    setFocus();
  }
}

void JapaneseTextEdit::acceptConversion() {
  if (m_conversionState == STATE_CONVERTING) {
    commitKanjiConversion();
    ensureCursorVisible();
    setFocus();
    emit cursorPositionChanged();
  }
}

void JapaneseTextEdit::rejectConversion() {
  if (m_conversionState == STATE_CONVERTING) {
    cancelKanjiConversion();
    ensureCursorVisible();
    setFocus();
  }
}

//===================================================================
//
//  Unicode Range Helpers
//
//===================================================================

/**
 * @brief Check if a character is hiragana (U+3040–U+309F)
 */
bool JapaneseTextEdit::isHiragana(QChar ch) {
  ushort u = ch.unicode();
  return (u >= 0x3040 && u <= 0x309F);
}

/**
 * @brief Check if a character is katakana (U+30A0–U+30FF)
 *
 * Includes the katakana-hiragana prolonged sound mark (ー U+30FC).
 */
bool JapaneseTextEdit::isKatakana(QChar ch) {
  ushort u = ch.unicode();
  return (u >= 0x30A0 && u <= 0x30FF);
}

/**
 * @brief Check if a character is either hiragana or katakana
 */
bool JapaneseTextEdit::isKana(QChar ch) {
  return isHiragana(ch) || isKatakana(ch);
}

/**
 * @brief Convert katakana characters to hiragana
 *
 * The EDICT dictionary indexes entries by hiragana reading, so when
 * the user types katakana directly, we need to normalize to hiragana
 * for dictionary lookup.  Hiragana and non-kana characters pass through
 * unchanged.
 */
QString JapaneseTextEdit::katakanaToHiragana(const QString &text) {
  QString result;
  result.reserve(text.length());
  for (const QChar &ch : text) {
    ushort u = ch.unicode();
    // Katakana U+30A1–U+30F6 maps to hiragana U+3041–U+3096
    if (u >= 0x30A1 && u <= 0x30F6) {
      result += QChar(u - 0x0060);
    } else {
      result += ch;
    }
  }
  return result;
}

//===================================================================
//
//  Search Operations
//
//===================================================================

/**
 * @brief Find the next occurrence of text, starting from cursor position
 * @return true if a match was found and selected
 */
bool JapaneseTextEdit::findNext(const QString &text, bool caseSensitive,
                                bool wrapAround) {
  if (text.isEmpty() || !m_firstParagraph)
    return false;

  Qt::CaseSensitivity cs =
      caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;

  // Start searching from current cursor position
  Paragraph *para = m_cursor.paragraph();
  int searchFrom = m_cursor.position();
  bool wrapped = false;

  while (para) {
    QString paraText = para->getText();
    int idx = paraText.indexOf(text, searchFrom, cs);

    if (idx >= 0) {
      // Found a match — select it
      m_selectionStart.set(para, nullptr, idx);
      m_selectionStart.normalize();
      m_selectionEnd.set(para, nullptr, idx + text.length());
      m_selectionEnd.normalize();
      m_hasSelection = true;
      m_cursor = m_selectionEnd;
      ensureCursorVisible();
      update();
      emit selectionChanged();
      return true;
    }

    // Move to next paragraph
    searchFrom = 0;
    para = para->next();

    // Wrap around if enabled and we've reached the end
    if (!para && wrapAround && !wrapped) {
      para = m_firstParagraph;
      wrapped = true;
    }

    // Stop if we've wrapped back to or past the cursor's paragraph
    if (wrapped && para == m_cursor.paragraph()) {
      // Search from 0 to original cursor position
      QString paraText2 = para->getText();
      int idx2 = paraText2.indexOf(text, 0, cs);
      if (idx2 >= 0 && idx2 < m_cursor.position()) {
        m_selectionStart.set(para, nullptr, idx2);
        m_selectionStart.normalize();
        m_selectionEnd.set(para, nullptr, idx2 + text.length());
        m_selectionEnd.normalize();
        m_hasSelection = true;
        m_cursor = m_selectionEnd;
        ensureCursorVisible();
        update();
        emit selectionChanged();
        return true;
      }
      break;
    }
  }

  return false; // Not found
}

/**
 * @brief Replace current selection if it matches find text, then find next
 * @return true if a replacement was made
 */
bool JapaneseTextEdit::replaceNext(const QString &find, const QString &replace,
                                   bool caseSensitive) {
  if (find.isEmpty())
    return false;

  // If we have a selection that matches the find text, replace it
  if (m_hasSelection) {
    QString sel = selectedText();
    bool matches = caseSensitive
                       ? (sel == find)
                       : (sel.compare(find, Qt::CaseInsensitive) == 0);
    if (matches) {
      deleteSelection();
      insertText(replace);
    }
  }

  // Find next occurrence
  return findNext(find, caseSensitive, true);
}

/**
 * @brief Replace all occurrences in the document
 * @return number of replacements made
 */
int JapaneseTextEdit::replaceAll(const QString &find, const QString &replace,
                                 bool caseSensitive) {
  if (find.isEmpty() || !m_firstParagraph)
    return 0;

  Qt::CaseSensitivity cs =
      caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
  int count = 0;

  CompoundCommand *compound = new CompoundCommand();

  Paragraph *para = m_firstParagraph;
  while (para) {
    QString paraText = para->getText();
    int offset = 0;

    while (true) {
      int idx = paraText.indexOf(find, offset, cs);
      if (idx < 0)
        break;

      // Add delete + insert commands (operating on adjusted positions)
      int adjustedIdx = idx;
      compound->addCommand(
          new DeleteTextCommand(para, adjustedIdx, find.length()));
      compound->addCommand(new InsertTextCommand(para, adjustedIdx, replace));

      offset = idx + find.length();
      // Update the paraText to reflect the replacement for next search
      paraText =
          paraText.left(idx) + replace + paraText.mid(idx + find.length());
      offset = idx + replace.length();
      count++;
    }
    para = para->next();
  }

  if (count > 0) {
    m_undoStack->push(compound);
    formatAllParagraphs();
    clearSelection();
    update();
    emit textChanged();
  } else {
    delete compound;
  }

  return count;
}
