//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Position Class                                 //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  This class handles cursor position and navigation within        //
//  the paragraph-based text structure.                             //
//                                                                   //
//===================================================================//

#ifndef POSITION_H
#define POSITION_H

#include "paragraph.h"

//--------------------------------
//
//  Class Position
//
//  Represents a cursor position in the document.
//  Tracks paragraph, line, and character position.
//
class Position {
public:
  Position();
  Position(Paragraph *para, Line *line, int pos);
  Position(const Position &other);

  // Assignment
  Position &operator=(const Position &other);

  // Navigation
  void moveLeft();              // Move cursor left one character
  void moveRight();             // Move cursor right one character
  void moveUp(int charWidth);   // Move cursor up one line
  void moveDown(int charWidth); // Move cursor down one line
  void moveToLineStart();       // Move to start of current line
  void moveToLineEnd();         // Move to end of current line
  void moveToParagraphStart();  // Move to start of paragraph
  void moveToParagraphEnd();    // Move to end of paragraph
  void moveToDocumentStart();   // Move to start of document
  void moveToDocumentEnd();     // Move to end of document

  // Position access
  Paragraph *paragraph() const { return m_paragraph; }
  Line *line() const { return m_line; }
  int position() const { return m_position; }

  // Position setting
  void setParagraph(Paragraph *para);
  void setLine(Line *line);
  void setPosition(int pos);
  void set(Paragraph *para, Line *line, int pos);

  // Validation
  bool isValid() const;
  void normalize(); // Ensure position is valid within constraints

  // Comparison
  bool operator==(const Position &other) const;
  bool operator!=(const Position &other) const;
  bool operator<(const Position &other) const;
  bool operator<=(const Position &other) const;
  bool operator>(const Position &other) const;
  bool operator>=(const Position &other) const;

  // Utility
  int absolutePosition()
      const; // Get absolute character position from start of paragraph

private:
  Paragraph *m_paragraph; // Current paragraph
  Line *m_line;           // Current line within paragraph
  int m_position;         // Character position within paragraph

  // Helper methods
  void findLineForPosition();     // Update m_line based on m_position
  Paragraph *getFirstParagraph(); // Get first paragraph in document
  Paragraph *getLastParagraph();  // Get last paragraph in document
};

#endif // POSITION_H
