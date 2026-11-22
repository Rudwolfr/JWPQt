#include "paragraph.h"
#include "japanesetextedit.h"
#include <QFontMetrics>

//===================================================================
//
//  Paragraph Implementation
//
//===================================================================

Paragraph::Paragraph()
    : m_firstLine(nullptr), m_lastLine(nullptr), m_next(nullptr),
      m_prev(nullptr), m_spacing(100), m_indentLeft(0), m_indentRight(0),
      m_indentFirst(0), m_pageBreak(false) {
  // Create initial line
  m_firstLine = m_lastLine = newLine();
}

Paragraph::~Paragraph() { deleteAllLines(); }

/**
 * @brief Add a character to the end of the paragraph (fast, for file loading)
 */
void Paragraph::addChar(ushort ch) { m_text.append(ch); }

/**
 * @brief Insert a string at the specified position
 */
void Paragraph::insertString(int pos, const QString &str) {
  if (pos < 0 || pos > m_text.size()) {
    pos = m_text.size();
  }

  // Convert QString to ushort vector
  for (int i = 0; i < str.length(); i++) {
    m_text.insert(pos + i, str.at(i).unicode());
  }
}

/**
 * @brief Delete character at position
 */
void Paragraph::deleteChar(int pos) {
  if (pos >= 0 && pos < m_text.size()) {
    m_text.remove(pos, 1);
  }
}

/**
 * @brief Delete multiple characters starting at position
 */
void Paragraph::deleteText(int pos, int length) {
  if (pos >= 0 && pos < m_text.size() && length > 0) {
    int actualLength = qMin(length, m_text.size() - pos);
    m_text.remove(pos, actualLength);
  }
}


/**
 * @brief Replace character at position
 */
void Paragraph::replaceChar(int pos, ushort ch) {
  if (pos >= 0 && pos < m_text.size()) {
    m_text[pos] = ch;
  }
}

/**
 * @brief Format the paragraph into lines based on width
 *
 * This is a simplified version of the original line-breaking algorithm.
 * It breaks lines based on available width.
 */
void Paragraph::format(JapaneseTextEdit *widget, int charWidth,
                       int lineHeight) {
  if (!widget)
    return;

  // Delete existing lines except the first
  Line *line = m_firstLine->next;
  while (line) {
    Line *next = line->next;
    deleteLine(line);
    line = next;
  }

  // Get widget width for line wrapping
  int widgetWidth = widget->width();
  if (widgetWidth <= 0)
    widgetWidth = 800; // Default width

  // Calculate maximum characters per line
  int maxCharsPerLine =
      (widgetWidth - m_indentLeft * charWidth - m_indentRight * charWidth) /
      charWidth;
  if (maxCharsPerLine < 1)
    maxCharsPerLine = 1;

  // First line has different indent
  int firstLineMax = maxCharsPerLine - m_indentFirst;
  if (firstLineMax < 1)
    firstLineMax = 1;

  // Format into lines
  int textPos = 0;
  int textLen = m_text.size();
  line = m_firstLine;

  while (textPos < textLen) {
    line->first = textPos;

    // Determine max length for this line
    int maxLen = (line == m_firstLine) ? firstLineMax : maxCharsPerLine;

    // Find line break point
    int lineLen = 0;
    int lastBreakPoint = 0;

    for (int i = 0; i < maxLen && textPos + i < textLen; i++) {
      ushort ch = m_text[textPos + i];

      // Check for explicit line break
      if (ch == '\n' || ch == '\r') {
        lineLen = i + 1;
        break;
      }

      // Update break point at spaces
      if (ch == ' ' || ch == 0x3000) { // Space or ideographic space
        lastBreakPoint = i + 1;
      }

      lineLen = i + 1;
    }

    // If we didn't reach end and have a break point, use it
    if (textPos + lineLen < textLen && lastBreakPoint > 0 &&
        lineLen >= maxLen) {
      lineLen = lastBreakPoint;
    }

    line->length = lineLen;
    textPos += lineLen;

    // Create new line if needed
    if (textPos < textLen) {
      if (!line->next) {
        Line *newline = newLine();
        newline->prev = line;
        line->next = newline;
        m_lastLine = newline;
      }
      line = line->next;
    }
  }
}

/**
 * @brief Set line spacing (in units of 100, so 100 = normal spacing)
 */
void Paragraph::setSpacing(int spacing) { m_spacing = spacing; }

/**
 * @brief Set indentation values
 */
void Paragraph::setIndent(int left, int right, int first) {
  m_indentLeft = left;
  m_indentRight = right;
  m_indentFirst = first;
}

/**
 * @brief Set page break flag
 */
void Paragraph::setPageBreak(bool pageBreak) { m_pageBreak = pageBreak; }

/**
 * @brief Get the entire paragraph text as QString
 */
QString Paragraph::getText() const {
  QString result;
  result.reserve(m_text.size());
  for (ushort ch : m_text) {
    result.append(QChar(ch));
  }
  return result;
}

/**
 * @brief Create a new line structure
 */
Line *Paragraph::newLine() { return new Line(); }

/**
 * @brief Delete a line structure
 */
void Paragraph::deleteLine(Line *line) {
  if (!line)
    return;

  // Unlink from list
  if (line->prev) {
    line->prev->next = line->next;
  }
  if (line->next) {
    line->next->prev = line->prev;
  }

  // Update first/last pointers
  if (line == m_firstLine) {
    m_firstLine = line->next;
  }
  if (line == m_lastLine) {
    m_lastLine = line->prev;
  }

  delete line;
}

/**
 * @brief Delete all lines
 */
void Paragraph::deleteAllLines() {
  Line *line = m_firstLine;
  while (line) {
    Line *next = line->next;
    delete line;
    line = next;
  }
  m_firstLine = m_lastLine = nullptr;
}

/**
 * @brief Calculate the horizontal pixel offset for the start of a line
 */
int Paragraph::calculateLineStart(Line *line, int charWidth) {
  if (!line)
    return 0;

  int offset = m_indentLeft * charWidth;

  // First line has additional offset
  if (line == m_firstLine) {
    offset += m_indentFirst * charWidth;
  }

  return offset;
}
