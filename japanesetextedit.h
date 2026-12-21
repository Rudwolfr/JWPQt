//===================================================================//
//                                                                   //
//  JWPce Qt6 Port - Japanese Text Edit Widget                      //
//  Ported from original JWPce by Glenn Rosenthal                   //
//                                                                   //
//  Custom Qt widget for Japanese text editing with support for     //
//  paragraph-based text structure and multiple input modes.        //
//                                                                   //
//===================================================================//

#ifndef JAPANESETEXTEDIT_H
#define JAPANESETEXTEDIT_H

#include "filemanager.h"
#include "kanjidict.h"
#include "paragraph.h"
#include "position.h"
#include "undostack.h"
#include <QFont>
#include <QScrollBar>
#include <QWidget>

// Forward declarations
class CandidateWindow;

class JapaneseTextEdit : public QWidget {
  Q_OBJECT

public:
  // Input modes
  enum InputMode {
    MODE_KANJI, // Japanese input with kana-kanji conversion
    MODE_ASCII, // Standard ASCII input
    MODE_JASCII // Japanese ASCII (half-width katakana)
  };

  // JWPce character / text conversion modes
  enum ConvertType {
    CONVERT_HIRAGANA,
    CONVERT_KATAKANA,
    CONVERT_FULLWIDTH,
    CONVERT_HALFWIDTH
  };

  explicit JapaneseTextEdit(QWidget *parent = nullptr);
  ~JapaneseTextEdit();

  // Content management
  void clear();
  QString toPlainText() const;
  void setPlainText(const QString &text);
  bool isEmpty() const;

  // File operations
  bool loadFromFile(const QString &filename);
  bool saveToFile(const QString &filename, FileManager::FileType type);
  QString lastError() const { return m_fileManager.lastError(); }

  // Input mode
  void setInputMode(InputMode mode);
  InputMode inputMode() const { return m_inputMode; }
  QString inputModeName() const;

  // Dictionary
  void setDictionary(KanjiDictionary *dict); // Replace current dictionary

  // Cursor and selection
  Position cursorPosition() const { return m_cursor; }
  void setCursorPosition(const Position &pos);
  void cursorLineColumn(int &line, int &col) const;
  bool hasSelection() const { return m_hasSelection; }
  QString selectedText() const;
  QString lookupTextAtCursor() const;
  void clearSelection();

  // Document modification tracking
  bool isModified() const;
  void setModified(bool modified);

  // Edit operations
  void undo();
  void redo();
  bool canUndo() const;
  bool canRedo() const;
  void setUndoLimit(int limit);
  int undoLimit() const;
  void cut();
  void copy();
  void paste();
  void selectAll();
  void insertTextAtCursor(const QString &text);
  void convertSelection(ConvertType type);

  // Search operations
  bool findNext(const QString &text, bool caseSensitive, bool wrapAround);
  bool replaceNext(const QString &find, const QString &replace,
                   bool caseSensitive);
  int replaceAll(const QString &find, const QString &replace,
                 bool caseSensitive);

  // Conversion control (for KanjiBar integration)
  void selectConversionCandidate(int index);
  void nextConversionCandidate();
  void previousConversionCandidate();
  void acceptConversion();
  void rejectConversion();

  // Font settings
  void setTextFont(const QFont &font);
  QFont textFont() const { return m_font; }

  // Get character dimensions
  int charWidth() const { return m_charWidth; }
  int charHeight() const { return m_charHeight; }

signals:
  void textChanged();
  void inputModeChanged(InputMode mode);
  void cursorPositionChanged();
  void selectionChanged();
  void undoAvailable(bool available);
  void redoAvailable(bool available);
  void modificationChanged(bool modified);
  void conversionStarted(const QString &kana,
                         const QVector<DictionaryEntry> &candidates,
                         int selectedIndex);
  void conversionCandidateChanged(int selectedIndex);
  void conversionCommitted(const QString &text);
  void conversionCancelled();

protected:
  // Qt event handlers
  void paintEvent(QPaintEvent *event) override;
  void keyPressEvent(QKeyEvent *event) override;
  void mousePressEvent(QMouseEvent *event) override;
  void mouseMoveEvent(QMouseEvent *event) override;
  void mouseReleaseEvent(QMouseEvent *event) override;
  void resizeEvent(QResizeEvent *event) override;
  void focusInEvent(QFocusEvent *event) override;
  void focusOutEvent(QFocusEvent *event) override;

  // IME event handlers
  void inputMethodEvent(QInputMethodEvent *event) override;
  QVariant inputMethodQuery(Qt::InputMethodQuery query) const override;

private slots:
  void handleVerticalScroll(int value);
  void handleHorizontalScroll(int value);
  void updateScrollBars();
  // Candidate window signals
  void onCandidateSelected(int index);
  void onCandidateCancelled();

private:
  // Document structure
  Paragraph *m_firstParagraph;
  Paragraph *m_lastParagraph;

  // Cursor and selection
  Position m_cursor;
  Position m_selectionStart;
  Position m_selectionEnd;
  bool m_hasSelection;
  bool m_selecting; // True during mouse drag selection

  // Input
  InputMode m_inputMode;
  QString m_compositionText; // For IME composition (legacy)

  // IME and romaji input
  QString m_romajiBuffer;  // Accumulated romaji characters
  QString m_kanaBuffer;    // Accumulated kana characters (direct kana input)
  QString m_preeditString; // Current preedit/composition text
  int m_preeditCursorPos;  // Cursor position in preedit string

  // Kanji conversion
  KanjiDictionary *m_ownedDictionary;    // Built-in fallback dictionary (owned)
  KanjiDictionary *m_dictionary;         // Active dictionary for lookup (non-owning)
  CandidateWindow *m_candidateWin;       // Candidate selection window
  QString m_conversionBuffer;            // Kana text being converted (original kana)
  int m_selectedCandidate;               // Currently selected candidate index
  QVector<DictionaryEntry> m_candidates; // Available conversion candidates

  // Conversion selection tracking (JWPXP SELECT_CONVERT equivalent)
  // During active conversion, the converted text (kana or kanji) is selected
  // in the document.  Cycling candidates replaces the selection in place.
  Position m_convertSelStart;            // Start of conversion selection
  Position m_convertSelEnd;              // End of conversion selection

  enum ConversionState {
    STATE_INPUT,     // Normal input/romaji
    STATE_CONVERTING // Active kanji conversion (text selected in document)
  };
  ConversionState m_conversionState;

  // File management
  FileManager m_fileManager;
  QString m_filename;

  // Undo/Redo
  UndoStack *m_undoStack;

  // Rendering
  QFont m_font;
  int m_charWidth;
  int m_charHeight;
  int m_lineSpacing;
  bool m_cursorVisible;

  // Scrolling
  QScrollBar *m_verticalScrollBar;
  QScrollBar *m_horizontalScrollBar;
  int m_scrollX;
  int m_scrollY;

  // Internal methods
  void initializeDocument();
  void deleteDocument();
  void formatAllParagraphs();
  void drawParagraph(QPainter &painter, Paragraph *para, int &y);
  void drawLine(QPainter &painter, Paragraph *para, Line *line, int x, int y);
  void drawCursor(QPainter &painter);
  void drawSelection(QPainter &painter);
  void updateCursor();
  void updateCharMetrics();
  Position positionFromPoint(const QPoint &point);
  QPoint pointFromPosition(const Position &pos) const;
  void ensureCursorVisible();

  // Text operations
  void insertText(const QString &text);
  void deleteSelection();
  void insertCharacter(ushort ch);
  void deleteCharacterBackward();
  void deleteCharacterForward();
  void splitParagraph();

  // IME and conversion operations
  void convertRomajiToKana();  // Convert romaji buffer to kana
  void commitComposition();    // Finalize and insert preedit text
  void cancelComposition();    // Cancel current composition
  void updatePreeditDisplay(); // Update display of preedit text

  // Kanji conversion operations
  void startKanjiConversion(const QString &kana); // Start kanji lookup
  void showKanjiCandidates();                     // Display candidate window
  void selectKanjiCandidate(int index);           // Select and insert candidate
  void commitKanjiConversion();                   // Accept current conversion (Enter)
  void cancelKanjiConversion();                   // Cancel kanji conversion
  void putKanji(const QString &text);             // Delete conversion selection, insert text, re-select

  // Unicode range helpers for kana detection
  static bool isHiragana(QChar ch);
  static bool isKatakana(QChar ch);
  static bool isKana(QChar ch);
  static QString katakanaToHiragana(const QString &text);

  // Cursor timer for blinking
  int m_cursorTimerId;
  void timerEvent(QTimerEvent *event) override;
};

#endif // JAPANESETEXTEDIT_H
