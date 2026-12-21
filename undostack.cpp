#include "undostack.h"
#include <QDebug>

//===================================================================
//
//  InsertTextCommand Implementation
//
//===================================================================

InsertTextCommand::InsertTextCommand(Paragraph *para, int offset,
                                     const QString &text)
    : m_paragraph(para), m_offset(offset), m_text(text), m_executed(false),
      m_canMerge(true) {}

InsertTextCommand::~InsertTextCommand() {}

void InsertTextCommand::execute() {
  if (m_paragraph && !m_text.isEmpty()) {
    m_paragraph->insertText(m_offset, m_text);
    m_executed = true;
  }
}

void InsertTextCommand::undo() {
  if (m_paragraph && m_executed && !m_text.isEmpty()) {
    m_paragraph->deleteText(m_offset, m_text.length());
  }
}

bool InsertTextCommand::mergeWith(const UndoCommand *other) {
  if (!m_canMerge || !other->canMerge()) {
    return false;
  }

  if (other->type() != type()) {
    return false;
  }

  const InsertTextCommand *otherInsert =
      static_cast<const InsertTextCommand *>(other);

  // Can only merge if inserting at the end of our text
  if (otherInsert->m_paragraph != m_paragraph) {
    return false;
  }

  if (otherInsert->m_offset != m_offset + m_text.length()) {
    return false;
  }

  // Don't merge if the new text contains newline
  if (otherInsert->m_text.contains('\n')) {
    return false;
  }

  // Merge the text
  m_text += otherInsert->m_text;
  return true;
}

//===================================================================
//
//  DeleteTextCommand Implementation
//
//===================================================================

DeleteTextCommand::DeleteTextCommand(Paragraph *para, int offset, int length)
    : m_paragraph(para), m_offset(offset), m_length(length), m_executed(false),
      m_canMerge(true) {}

DeleteTextCommand::~DeleteTextCommand() {}

void DeleteTextCommand::execute() {
  if (m_paragraph && m_length > 0) {
    // Store the text being deleted
    m_deletedText = m_paragraph->getText().mid(m_offset, m_length);
    m_paragraph->deleteText(m_offset, m_length);
    m_executed = true;
  }
}

void DeleteTextCommand::undo() {
  if (m_paragraph && m_executed && !m_deletedText.isEmpty()) {
    m_paragraph->insertText(m_offset, m_deletedText);
  }
}

bool DeleteTextCommand::mergeWith(const UndoCommand *other) {
  if (!m_canMerge || !other->canMerge()) {
    return false;
  }

  if (other->type() != type()) {
    return false;
  }

  const DeleteTextCommand *otherDelete =
      static_cast<const DeleteTextCommand *>(other);

  // Can only merge if same paragraph
  if (otherDelete->m_paragraph != m_paragraph) {
    return false;
  }

  // Forward delete (Del key) - deleting at same position
  if (otherDelete->m_offset == m_offset) {
    m_length += otherDelete->m_length;
    if (m_executed && !otherDelete->m_deletedText.isEmpty()) {
      m_deletedText += otherDelete->m_deletedText;
    }
    return true;
  }

  // Backward delete (Backspace) - deleting before current position
  if (otherDelete->m_offset + otherDelete->m_length == m_offset) {
    m_offset = otherDelete->m_offset;
    m_length += otherDelete->m_length;
    if (m_executed && !otherDelete->m_deletedText.isEmpty()) {
      m_deletedText = otherDelete->m_deletedText + m_deletedText;
    }
    return true;
  }

  return false;
}

//===================================================================
//
//  InsertParagraphCommand Implementation
//
//===================================================================

InsertParagraphCommand::InsertParagraphCommand(Paragraph *prevPara,
                                               Paragraph *newPara)
    : m_prevParagraph(prevPara), m_newParagraph(newPara), m_executed(false) {}

InsertParagraphCommand::~InsertParagraphCommand() {
  // Don't delete paragraphs - they're owned by the document
}

void InsertParagraphCommand::execute() {
  if (m_newParagraph) {
    // Link the new paragraph after the previous one
    if (m_prevParagraph) {
      m_newParagraph->m_next = m_prevParagraph->m_next;
      m_prevParagraph->m_next = m_newParagraph;
    }
    m_executed = true;
  }
}

void InsertParagraphCommand::undo() {
  if (m_executed && m_newParagraph) {
    // Unlink the paragraph
    if (m_prevParagraph) {
      m_prevParagraph->m_next = m_newParagraph->m_next;
      m_newParagraph->m_next = nullptr;
    }
  }
}

//===================================================================
//
//  DeleteParagraphCommand Implementation
//
//===================================================================

DeleteParagraphCommand::DeleteParagraphCommand(Paragraph *para,
                                               Paragraph **firstParagraph,
                                               Paragraph **lastParagraph)
    : m_paragraph(para), m_prevParagraph(para ? para->m_prev : nullptr),
      m_nextParagraph(para ? para->m_next : nullptr),
      m_firstParagraph(firstParagraph), m_lastParagraph(lastParagraph),
      m_executed(false), m_owned(false) {}

DeleteParagraphCommand::~DeleteParagraphCommand() {
  if (m_owned && m_paragraph) {
    delete m_paragraph;
  }
}

void DeleteParagraphCommand::execute() {
  if (!m_paragraph)
    return;

  // Unlink from the linked list
  if (m_prevParagraph) {
    m_prevParagraph->m_next = m_nextParagraph;
  } else if (m_firstParagraph) {
    *m_firstParagraph = m_nextParagraph;
  }

  if (m_nextParagraph) {
    m_nextParagraph->m_prev = m_prevParagraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_prevParagraph;
  }

  m_paragraph->m_prev = nullptr;
  m_paragraph->m_next = nullptr;
  m_executed = true;
  m_owned = true;
}

void DeleteParagraphCommand::undo() {
  if (!m_executed || !m_paragraph)
    return;

  // Re-link into the linked list
  m_paragraph->m_prev = m_prevParagraph;
  m_paragraph->m_next = m_nextParagraph;

  if (m_prevParagraph) {
    m_prevParagraph->m_next = m_paragraph;
  } else if (m_firstParagraph) {
    *m_firstParagraph = m_paragraph;
  }

  if (m_nextParagraph) {
    m_nextParagraph->m_prev = m_paragraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_paragraph;
  }

  m_owned = false;
}

//===================================================================
//
//  MergeParagraphCommand Implementation
//
//===================================================================

MergeParagraphCommand::MergeParagraphCommand(Paragraph *para,
                                             Paragraph *nextPara,
                                             Paragraph **firstParagraph,
                                             Paragraph **lastParagraph)
    : m_paragraph(para), m_nextParagraph(nextPara),
      m_firstParagraph(firstParagraph), m_lastParagraph(lastParagraph),
      m_mergeOffset(para ? para->length() : 0), m_executed(false) {
  if (nextPara) {
    m_mergedText = nextPara->getText();
  }
}

MergeParagraphCommand::~MergeParagraphCommand() {
  // If executed, we own m_nextParagraph (it was unlinked)
  if (m_executed && m_nextParagraph) {
    delete m_nextParagraph;
  }
}

void MergeParagraphCommand::execute() {
  if (!m_paragraph || !m_nextParagraph)
    return;

  // Append text from next paragraph to current paragraph
  for (int i = 0; i < m_mergedText.length(); i++) {
    m_paragraph->addChar(m_mergedText.at(i).unicode());
  }

  // Unlink the next paragraph
  Paragraph *afterNext = m_nextParagraph->m_next;
  m_paragraph->m_next = afterNext;
  if (afterNext) {
    afterNext->m_prev = m_paragraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_paragraph;
  }

  m_nextParagraph->m_prev = nullptr;
  m_nextParagraph->m_next = nullptr;
  m_executed = true;
}

void MergeParagraphCommand::undo() {
  if (!m_executed || !m_paragraph || !m_nextParagraph)
    return;

  // Remove the merged text from current paragraph
  m_paragraph->deleteText(m_mergeOffset, m_mergedText.length());

  // Re-link the next paragraph
  Paragraph *afterThis = m_paragraph->m_next;
  m_paragraph->m_next = m_nextParagraph;
  m_nextParagraph->m_prev = m_paragraph;
  m_nextParagraph->m_next = afterThis;
  if (afterThis) {
    afterThis->m_prev = m_nextParagraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_nextParagraph;
  }

  m_executed = false;
}

//===================================================================
//
//  CompoundCommand Implementation
//
//===================================================================

CompoundCommand::CompoundCommand() : m_executed(false) {}

CompoundCommand::~CompoundCommand() { qDeleteAll(m_commands); }

void CompoundCommand::addCommand(UndoCommand *command) {
  if (command) {
    m_commands.append(command);
  }
}

void CompoundCommand::execute() {
  for (UndoCommand *cmd : m_commands) {
    cmd->execute();
  }
  m_executed = true;
}

void CompoundCommand::undo() {
  if (!m_executed)
    return;
  // Undo in reverse order
  for (int i = m_commands.size() - 1; i >= 0; i--) {
    m_commands[i]->undo();
  }
}

//===================================================================
//
//  SplitParagraphCommand Implementation
//
//===================================================================

SplitParagraphCommand::SplitParagraphCommand(Paragraph *para, int splitPos,
                                             Paragraph **firstParagraph,
                                             Paragraph **lastParagraph)
    : m_paragraph(para), m_newParagraph(new Paragraph()),
      m_firstParagraph(firstParagraph), m_lastParagraph(lastParagraph),
      m_splitPos(splitPos), m_executed(false) {}

SplitParagraphCommand::~SplitParagraphCommand() {
  // If not executed (or has been undone), we own the orphaned new paragraph
  if (!m_executed && m_newParagraph) {
    delete m_newParagraph;
  }
}

void SplitParagraphCommand::execute() {
  if (!m_paragraph || !m_newParagraph)
    return;

  // Capture text from split position to end (at execute time for compound
  // correctness)
  m_splitText = m_paragraph->getText().mid(m_splitPos);

  // Clear new paragraph (needed for redo) and populate with split text
  while (m_newParagraph->length() > 0) {
    m_newParagraph->deleteChar(0);
  }
  for (int i = 0; i < m_splitText.length(); i++) {
    m_newParagraph->addChar(m_splitText.at(i).unicode());
  }

  // Remove split text from original paragraph
  int removeLen = m_paragraph->length() - m_splitPos;
  if (removeLen > 0) {
    m_paragraph->deleteText(m_splitPos, removeLen);
  }

  // Link new paragraph after original
  Paragraph *nextPara = m_paragraph->m_next;
  m_paragraph->m_next = m_newParagraph;
  m_newParagraph->m_prev = m_paragraph;
  m_newParagraph->m_next = nextPara;
  if (nextPara) {
    nextPara->m_prev = m_newParagraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_newParagraph;
  }

  m_executed = true;
}

void SplitParagraphCommand::undo() {
  if (!m_executed || !m_paragraph || !m_newParagraph)
    return;

  // Restore split text to original paragraph
  m_paragraph->insertString(m_splitPos, m_splitText);

  // Unlink new paragraph
  Paragraph *nextPara = m_newParagraph->m_next;
  m_paragraph->m_next = nextPara;
  if (nextPara) {
    nextPara->m_prev = m_paragraph;
  } else if (m_lastParagraph) {
    *m_lastParagraph = m_paragraph;
  }

  m_newParagraph->m_prev = nullptr;
  m_newParagraph->m_next = nullptr;

  // Clear new paragraph text
  while (m_newParagraph->length() > 0) {
    m_newParagraph->deleteChar(0);
  }

  m_executed = false;
}

//===================================================================
//
//  UndoStack Implementation
//
//===================================================================

UndoStack::UndoStack(QObject *parent)
    : QObject(parent), m_currentIndex(0), m_cleanIndex(0), m_undoLimit(100),
      m_lastCanUndo(false), m_lastCanRedo(false), m_lastIsClean(true) {}

UndoStack::~UndoStack() { clear(); }

void UndoStack::push(UndoCommand *command) {
  if (!command) {
    return;
  }

  // Remove any commands after current index (they were undone)
  while (m_commands.size() > m_currentIndex) {
    delete m_commands.takeLast();
  }

  // Execute the new command before attempting to merge so edits and
  // captured state (such as DeleteTextCommand::m_deletedText) are applied.
  command->execute();

  bool merged = false;

  // Try to merge with the last command if possible
  // Never merge across the saved/clean index so post-save edits remain dirty & undoable to save point
  if (m_currentIndex > 0 && m_currentIndex == m_commands.size() &&
      m_currentIndex != m_cleanIndex) {
    UndoCommand *lastCmd = m_commands[m_currentIndex - 1];
    if (lastCmd->canMerge() && lastCmd->mergeWith(command)) {
      merged = true;
      delete command;
    }
  }

  if (!merged) {
    // Add to stack
    m_commands.append(command);
    m_currentIndex++;

    // Check undo limit
    checkUndoLimit();
  }

  emitSignals();
}

void UndoStack::undo() {
  if (!canUndo()) {
    return;
  }

  m_currentIndex--;
  m_commands[m_currentIndex]->undo();

  emitSignals();
}

void UndoStack::redo() {
  if (!canRedo()) {
    return;
  }

  m_commands[m_currentIndex]->execute();
  m_currentIndex++;

  emitSignals();
}

void UndoStack::clear() {
  qDeleteAll(m_commands);
  m_commands.clear();
  m_currentIndex = 0;
  m_cleanIndex = 0;
  emitSignals();
}

bool UndoStack::canUndo() const { return m_currentIndex > 0; }

bool UndoStack::canRedo() const { return m_currentIndex < m_commands.size(); }

void UndoStack::setClean() {
  m_cleanIndex = m_currentIndex;
  emitSignals();
}

void UndoStack::setUndoLimit(int limit) {
  if (limit < 0) {
    limit = 0;
  }
  m_undoLimit = limit;
  checkUndoLimit();
}

void UndoStack::checkUndoLimit() {
  if (m_undoLimit <= 0) {
    return;
  }

  // Remove old commands if we exceed the limit
  while (m_commands.size() > m_undoLimit) {
    delete m_commands.takeFirst();
    m_currentIndex--;
    if (m_cleanIndex > 0) {
      m_cleanIndex--;
    }
  }

  // Make sure indices are valid
  if (m_currentIndex < 0) {
    m_currentIndex = 0;
  }
  if (m_cleanIndex < 0) {
    m_cleanIndex = -1; // Clean state is no longer in stack
  }
}

void UndoStack::emitSignals() {
  bool nowCanUndo = canUndo();
  bool nowCanRedo = canRedo();
  bool nowIsClean = isClean();

  if (nowCanUndo != m_lastCanUndo) {
    m_lastCanUndo = nowCanUndo;
    emit canUndoChanged(nowCanUndo);
  }

  if (nowCanRedo != m_lastCanRedo) {
    m_lastCanRedo = nowCanRedo;
    emit canRedoChanged(nowCanRedo);
  }

  if (nowIsClean != m_lastIsClean) {
    m_lastIsClean = nowIsClean;
    emit cleanChanged(nowIsClean);
  }

  emit indexChanged(m_currentIndex);
}
