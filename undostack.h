#ifndef UNDOSTACK_H
#define UNDOSTACK_H

#include "paragraph.h"
#include "position.h"
#include <QObject>
#include <QString>
#include <QVector>

//===================================================================
//
//  UndoCommand - Base class for undoable commands
//
//===================================================================

class UndoCommand {
public:
  virtual ~UndoCommand() {}

  // Execute the command (for redo)
  virtual void execute() = 0;

  // Undo the command
  virtual void undo() = 0;

  // Try to merge with another command (for consecutive typing)
  // Returns true if merge was successful
  virtual bool mergeWith(const UndoCommand *other) { return false; }

  // Get command type for merging
  virtual int type() const { return 0; }

  // Check if this command can be merged
  virtual bool canMerge() const { return false; }
};

//===================================================================
//
//  InsertTextCommand - Command for text insertion
//
//===================================================================

class InsertTextCommand : public UndoCommand {
public:
  InsertTextCommand(Paragraph *para, int offset, const QString &text);
  ~InsertTextCommand() override;

  void execute() override;
  void undo() override;
  bool mergeWith(const UndoCommand *other) override;
  int type() const override { return 1; }
  bool canMerge() const override { return m_canMerge; }

private:
  Paragraph *m_paragraph;
  int m_offset;
  QString m_text;
  bool m_executed;
  bool m_canMerge;
};

//===================================================================
//
//  DeleteTextCommand - Command for text deletion
//
//===================================================================

class DeleteTextCommand : public UndoCommand {
public:
  DeleteTextCommand(Paragraph *para, int offset, int length);
  ~DeleteTextCommand() override;

  void execute() override;
  void undo() override;
  bool mergeWith(const UndoCommand *other) override;
  int type() const override { return 2; }
  bool canMerge() const override { return m_canMerge; }

protected:
  Paragraph *m_paragraph;
  int m_offset;
  int m_length;
  QString m_deletedText; // Store deleted text for undo
  bool m_executed;
  bool m_canMerge;
};

//===================================================================
//
//  InsertParagraphCommand - Command for paragraph insertion
//
//===================================================================

class InsertParagraphCommand : public UndoCommand {
public:
  InsertParagraphCommand(Paragraph *prevPara, Paragraph *newPara);
  ~InsertParagraphCommand() override;

  void execute() override;
  void undo() override;
  int type() const override { return 3; }

private:
  Paragraph *m_prevParagraph;
  Paragraph *m_newParagraph;
  bool m_executed;
};

//===================================================================
//
//  DeleteParagraphCommand - Command for paragraph deletion
//
//===================================================================

class DeleteParagraphCommand : public UndoCommand {
public:
  DeleteParagraphCommand(Paragraph *para, Paragraph **firstParagraph,
                         Paragraph **lastParagraph);
  ~DeleteParagraphCommand() override;

  void execute() override;
  void undo() override;
  int type() const override { return 4; }

private:
  Paragraph *m_paragraph;
  Paragraph *m_prevParagraph;
  Paragraph *m_nextParagraph;
  Paragraph **m_firstParagraph; // Pointer to document's first paragraph ptr
  Paragraph **m_lastParagraph;  // Pointer to document's last paragraph ptr
  bool m_executed;
  bool m_owned; // True if we own the paragraph memory
};

//===================================================================
//
//  CompoundCommand - Groups multiple commands as a single undo unit
//
//===================================================================

class CompoundCommand : public UndoCommand {
public:
  CompoundCommand();
  ~CompoundCommand() override;

  void addCommand(UndoCommand *command);
  void execute() override;
  void undo() override;
  int type() const override { return 5; }

private:
  QVector<UndoCommand *> m_commands;
  bool m_executed;
};

//===================================================================
//
//  MergeParagraphCommand - Merges next paragraph into current
//
//===================================================================

class MergeParagraphCommand : public UndoCommand {
public:
  MergeParagraphCommand(Paragraph *para, Paragraph *nextPara,
                        Paragraph **firstParagraph, Paragraph **lastParagraph);
  ~MergeParagraphCommand() override;

  void execute() override;
  void undo() override;
  int type() const override { return 6; }

private:
  Paragraph *m_paragraph;       // Paragraph to merge into
  Paragraph *m_nextParagraph;   // Paragraph being merged (absorbed)
  Paragraph **m_firstParagraph;
  Paragraph **m_lastParagraph;
  int m_mergeOffset;            // Position in m_paragraph where merge happened
  QString m_mergedText;         // Text that was moved from m_nextParagraph
  bool m_executed;
};

//===================================================================
//
//  SplitParagraphCommand - Splits a paragraph into two at a position
//
//===================================================================

class SplitParagraphCommand : public UndoCommand {
public:
  SplitParagraphCommand(Paragraph *para, int splitPos,
                        Paragraph **firstParagraph, Paragraph **lastParagraph);
  ~SplitParagraphCommand() override;

  void execute() override;
  void undo() override;
  int type() const override { return 7; }

  Paragraph *newParagraph() const { return m_newParagraph; }

private:
  Paragraph *m_paragraph;       // Paragraph to split
  Paragraph *m_newParagraph;    // New paragraph created by split
  Paragraph **m_firstParagraph;
  Paragraph **m_lastParagraph;
  int m_splitPos;               // Position to split at
  QString m_splitText;          // Text moved to new paragraph
  bool m_executed;
};

//===================================================================
//
//  UndoStack - Manages undo/redo command history
//
//===================================================================

class UndoStack : public QObject {
  Q_OBJECT

public:
  explicit UndoStack(QObject *parent = nullptr);
  ~UndoStack();

  // Push a new command onto the stack
  void push(UndoCommand *command);

  // Undo the last command
  void undo();

  // Redo the last undone command
  void redo();

  // Clear all commands
  void clear();

  // Query stack state
  bool canUndo() const;
  bool canRedo() const;
  bool isClean() const { return m_currentIndex == m_cleanIndex; }

  // Mark current state as clean (saved)
  void setClean();

  // Get stack size limit
  int undoLimit() const { return m_undoLimit; }
  void setUndoLimit(int limit);

  // Get current command counts
  int count() const { return m_commands.size(); }
  int index() const { return m_currentIndex; }

signals:
  void canUndoChanged(bool canUndo);
  void canRedoChanged(bool canRedo);
  void cleanChanged(bool clean);
  void indexChanged(int index);

private:
  void checkUndoLimit();
  void emitSignals();

  QVector<UndoCommand *> m_commands;
  int m_currentIndex;  // Index of next command to execute
  int m_cleanIndex;    // Index when stack was clean
  int m_undoLimit;     // Maximum number of commands to keep
  bool m_lastCanUndo;
  bool m_lastCanRedo;
  bool m_lastIsClean;
};

#endif // UNDOSTACK_H
