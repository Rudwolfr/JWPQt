//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Paragraph Class                                //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  This module contains the paragraph class for Qt6.               //
//  Refactored from jwp_para.h to use Qt data structures.           //
//                                                                   //
//===================================================================//

#ifndef PARAGRAPH_H
#define PARAGRAPH_H

#include <QString>
#include <QVector>

// Forward declarations
class JapaneseTextEdit;
class Position;

//--------------------------------
//
//  Struct Line
//
//  Specifies a line break within a paragraph.
//
struct Line {
  int first;  // Offset of first character for line
  int length; // Length of line
  Line *next; // Next line
  Line *prev; // Previous line

  Line() : first(0), length(0), next(nullptr), prev(nullptr) {}
};

//--------------------------------
//
//  Class Paragraph
//
//  Defines a paragraph (basic unit of editor) and operations
//  that can be performed on it.
//
class Paragraph {
  friend class Position;
  friend class JapaneseTextEdit;
  friend class InsertParagraphCommand;
  friend class DeleteParagraphCommand;
  friend class MergeParagraphCommand;
  friend class SplitParagraphCommand;

public:
  Paragraph();
  ~Paragraph();

  // Character operations
  void addChar(ushort ch); // Fast add character (for file reads)
  void insertString(int pos, const QString &str); // Insert string at position
  void insertText(int pos, const QString &text) { insertString(pos, text); } // Alias for undo stack
  void deleteChar(int pos);             // Delete character at position
  void deleteText(int pos, int length); // Delete multiple characters
  void replaceChar(int pos, ushort ch); // Replace character at position

  // Formatting
  void format(JapaneseTextEdit *widget, int charWidth, int lineHeight);
  void setSpacing(int spacing); // Set line spacing (in 100ths)
  void setIndent(int left, int right,
                 int first);         // Set indents (in character units)
  void setPageBreak(bool pageBreak); // Set page break flag

  // Properties
  QString getText() const;                        // Get entire paragraph text
  int length() const { return m_text.size(); }    // Number of characters
  Line *firstLine() const { return m_firstLine; } // First line pointer
  Line *lastLine() const { return m_lastLine; }   // Last line pointer
  Paragraph *next() const { return m_next; }      // Next paragraph
  Paragraph *prev() const { return m_prev; }      // Previous paragraph

  // Get character at position
  ushort charAt(int pos) const {
    if (pos >= 0 && pos < m_text.size())
      return m_text[pos];
    return 0;
  }

private:
  // Text storage
  QVector<ushort> m_text; // Actual text (Unicode/Kanji)

  // Line structure
  Line *m_firstLine; // First line
  Line *m_lastLine;  // Last line

  // Linked list
  Paragraph *m_next; // Next paragraph
  Paragraph *m_prev; // Previous paragraph

  // Formatting
  int m_spacing;     // Line spacing in units of 100
  int m_indentLeft;  // Left margin (kanji units)
  int m_indentRight; // Right margin (kanji units)
  int m_indentFirst; // First line offset (kanji units)
  bool m_pageBreak;  // Page break flag

  // Internal methods
  Line *newLine();             // Create new line
  void deleteLine(Line *line); // Delete line
  void deleteAllLines();       // Delete all lines
  int calculateLineStart(Line *line,
                         int charWidth); // Calculate pixel offset of line start
};

#endif // PARAGRAPH_H
