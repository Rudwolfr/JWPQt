#include "position.h"

//===================================================================
//
//  Position Implementation
//
//===================================================================

Position::Position() : m_paragraph(nullptr), m_line(nullptr), m_position(0) {}

Position::Position(Paragraph *para, Line *line, int pos)
    : m_paragraph(para), m_line(line), m_position(pos) {
  normalize();
}

Position::Position(const Position &other)
    : m_paragraph(other.m_paragraph), m_line(other.m_line),
      m_position(other.m_position) {}

Position &Position::operator=(const Position &other) {
  m_paragraph = other.m_paragraph;
  m_line = other.m_line;
  m_position = other.m_position;
  return *this;
}

/**
 * @brief Move cursor left one character
 */
void Position::moveLeft() {
  if (!m_paragraph)
    return;

  if (m_position > 0) {
    m_position--;
    findLineForPosition();
  } else if (m_paragraph->m_prev) {
    // Move to end of previous paragraph
    m_paragraph = m_paragraph->m_prev;
    m_position = m_paragraph->length();
    m_line = m_paragraph->m_lastLine;
  }
}

/**
 * @brief Move cursor right one character
 */
void Position::moveRight() {
  if (!m_paragraph)
    return;

  if (m_position < m_paragraph->length()) {
    m_position++;
    findLineForPosition();
  } else if (m_paragraph->m_next) {
    // Move to start of next paragraph
    m_paragraph = m_paragraph->m_next;
    m_position = 0;
    m_line = m_paragraph->m_firstLine;
  }
}

/**
 * @brief Move cursor up one line
 */
void Position::moveUp(int charWidth) {
  if (!m_paragraph || !m_line)
    return;

  if (m_line->prev) {
    // Move to previous line in same paragraph
    m_line = m_line->prev;

    // Try to maintain horizontal position
    int relativePos = m_position - m_line->next->first;
    m_position = m_line->first + relativePos;

    // Clamp to line bounds
    int lineEnd = m_line->first + m_line->length;
    if (!m_line->next) {
      // Last line: allow cursor at paragraph end
      if (m_position > m_paragraph->length()) {
        m_position = m_paragraph->length();
      }
    } else if (m_position >= lineEnd) {
      // Non-last line: clamp to last char (next line starts at lineEnd)
      m_position = lineEnd > m_line->first ? lineEnd - 1 : m_line->first;
    }
    if (m_position < m_line->first) {
      m_position = m_line->first;
    }
  } else if (m_paragraph->m_prev) {
    // Move to last line of previous paragraph
    m_paragraph = m_paragraph->m_prev;
    m_line = m_paragraph->m_lastLine;
    m_position = m_line ? m_paragraph->length() : 0;
  }

  normalize();
}

/**
 * @brief Move cursor down one line
 */
void Position::moveDown(int charWidth) {
  if (!m_paragraph || !m_line)
    return;

  if (m_line->next) {
    // Move to next line in same paragraph
    int relativePos = m_position - m_line->first;
    m_line = m_line->next;
    m_position = m_line->first + relativePos;

    // Clamp to line bounds
    int lineEnd = m_line->first + m_line->length;
    if (!m_line->next) {
      // Last line: allow cursor at paragraph end
      if (m_position > m_paragraph->length()) {
        m_position = m_paragraph->length();
      }
    } else if (m_position >= lineEnd) {
      // Non-last line: clamp to last char (next line starts at lineEnd)
      m_position = lineEnd > m_line->first ? lineEnd - 1 : m_line->first;
    }
    if (m_position < m_line->first) {
      m_position = m_line->first;
    }
  } else if (m_paragraph->m_next) {
    // Move to first line of next paragraph
    m_paragraph = m_paragraph->m_next;
    m_line = m_paragraph->m_firstLine;
    m_position = m_line ? m_line->first : 0;
  }

  normalize();
}

/**
 * @brief Move to start of current line
 */
void Position::moveToLineStart() {
  if (!m_line)
    return;
  m_position = m_line->first;
}

/**
 * @brief Move to end of current line
 */
void Position::moveToLineEnd() {
  if (!m_line)
    return;
  m_position = m_line->first + m_line->length;
  if (m_position > 0 && m_paragraph) {
    // Don't go past end of paragraph
    if (m_position > m_paragraph->length()) {
      m_position = m_paragraph->length();
    }
    // Move back from newline character
    if (m_position > 0) {
      ushort ch = m_paragraph->charAt(m_position - 1);
      if (ch == '\n' || ch == '\r') {
        m_position--;
      }
    }
  }
}

/**
 * @brief Move to start of paragraph
 */
void Position::moveToParagraphStart() {
  if (!m_paragraph)
    return;
  m_position = 0;
  m_line = m_paragraph->m_firstLine;
}

/**
 * @brief Move to end of paragraph
 */
void Position::moveToParagraphEnd() {
  if (!m_paragraph)
    return;
  m_position = m_paragraph->length();
  m_line = m_paragraph->m_lastLine;
}

/**
 * @brief Move to start of document
 */
void Position::moveToDocumentStart() {
  m_paragraph = getFirstParagraph();
  if (m_paragraph) {
    m_position = 0;
    m_line = m_paragraph->m_firstLine;
  }
}

/**
 * @brief Move to end of document
 */
void Position::moveToDocumentEnd() {
  m_paragraph = getLastParagraph();
  if (m_paragraph) {
    m_position = m_paragraph->length();
    m_line = m_paragraph->m_lastLine;
  }
}

/**
 * @brief Set paragraph pointer
 */
void Position::setParagraph(Paragraph *para) {
  m_paragraph = para;
  if (para) {
    m_line = para->m_firstLine;
    m_position = 0;
  } else {
    m_line = nullptr;
    m_position = 0;
  }
}

/**
 * @brief Set line pointer
 */
void Position::setLine(Line *line) {
  m_line = line;
  if (line) {
    m_position = line->first;
  }
}

/**
 * @brief Set character position
 */
void Position::setPosition(int pos) {
  m_position = pos;
  normalize();
}

/**
 * @brief Set all position components
 */
void Position::set(Paragraph *para, Line *line, int pos) {
  m_paragraph = para;
  m_line = line;
  m_position = pos;
  normalize();
}

/**
 * @brief Check if position is valid
 */
bool Position::isValid() const { return m_paragraph != nullptr; }

/**
 * @brief Ensure position is within valid bounds
 */
void Position::normalize() {
  if (!m_paragraph) {
    m_line = nullptr;
    m_position = 0;
    return;
  }

  // Clamp position to paragraph length
  if (m_position < 0) {
    m_position = 0;
  }
  if (m_position > m_paragraph->length()) {
    m_position = m_paragraph->length();
  }

  // Update line to match position
  findLineForPosition();
}

/**
 * @brief Find the correct line for the current position
 */
void Position::findLineForPosition() {
  if (!m_paragraph || !m_paragraph->m_firstLine) {
    m_line = nullptr;
    return;
  }

  Line *line = m_paragraph->m_firstLine;
  while (line) {
    int lineEnd = line->first + line->length;
    if (m_position >= line->first && m_position < lineEnd) {
      m_line = line;
      return;
    }
    if (m_position == lineEnd && !line->next) {
      // At end of last line
      m_line = line;
      return;
    }
    line = line->next;
  }

  // Default to last line if not found
  m_line = m_paragraph->m_lastLine;
}

/**
 * @brief Get absolute character position from start of paragraph
 */
int Position::absolutePosition() const { return m_position; }

/**
 * @brief Get first paragraph in document
 */
Paragraph *Position::getFirstParagraph() {
  if (!m_paragraph)
    return nullptr;

  Paragraph *para = m_paragraph;
  while (para->m_prev) {
    para = para->m_prev;
  }
  return para;
}

/**
 * @brief Get last paragraph in document
 */
Paragraph *Position::getLastParagraph() {
  if (!m_paragraph)
    return nullptr;

  Paragraph *para = m_paragraph;
  while (para->m_next) {
    para = para->m_next;
  }
  return para;
}

//===================================================================
//
//  Comparison Operators
//
//===================================================================

bool Position::operator==(const Position &other) const {
  return m_paragraph == other.m_paragraph && m_position == other.m_position;
}

bool Position::operator!=(const Position &other) const {
  return !(*this == other);
}

bool Position::operator<(const Position &other) const {
  if (m_paragraph == other.m_paragraph) {
    return m_position < other.m_position;
  }

  // Compare paragraphs by traversing the list
  Paragraph *para = m_paragraph;
  while (para) {
    if (para == other.m_paragraph) {
      return true; // m_paragraph comes before other.m_paragraph
    }
    para = para->m_next;
  }
  return false;
}

bool Position::operator<=(const Position &other) const {
  return *this < other || *this == other;
}

bool Position::operator>(const Position &other) const {
  return !(*this <= other);
}

bool Position::operator>=(const Position &other) const {
  return !(*this < other);
}
