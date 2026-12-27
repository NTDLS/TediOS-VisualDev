////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEEDITOR_H_
#define _VISUALDEV_CODEEDITOR_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeEditor: a ScintillaEditor that knows about blocks, words and bookmarks. The menu of the form has the keys for them.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Scintilla/ScintillaEditor.h"
#include "Common/BuildTools/Strings.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class CodeEditor : public ScintillaEditor {
public:
	CodeEditor(void);

	bool GoToMatchingBrace(void);		//From the brace at the cursor, or before it. False if there is none.
	void CutLine(void) { this->Send(SCI_LINECUT); }
	void DeleteLine(void) { this->Send(SCI_LINEDELETE); }
	void ChangeCase(bool bUpper) { this->Send(bUpper ? SCI_UPPERCASE : SCI_LOWERCASE); }	//Of the selection.
	void GoToPlace(int iLine, int iColumn);	//The column is a byte. The cursor stays in the line.
	String WordAtCursor(void);			//The selection if it is in one line, or the word there.
	String ExpressionAtCursor(void);	//Like WordAtCursor(), but with what is before a member: pForm->Items.
	//The same for the mouse, after MouseRested. Empty if a part of it is missing, like in "Find()->iCount": what is there is not iCount.
	//	*pStart and *pLength are the word, or the selection.
	String ExpressionAtMouse(long *pStart, long *pLength);
	void TrimLines(void);				//Removes the spaces and tabs at their ends, as one step to undo.
	void ToggleBookmark(void);
	bool GoToBookmark(bool bForward);	//Wraps. False if there is none.
	bool IncludeAtCursor(String *pName, bool *pSystem);	//The file of an #include in this line. *pSystem: with "<".

	//The Up and Down keys raise HintStep in place of moving the cursor, while there is a hint and no list. HintDirection() is then 1 or -1.
	void SetHintKeys(bool bUse) { this->bHintKeys = bUse; }
	EventHandler HintStep;
	int HintDirection(void) { return this->iHintDirection; }

	//A click on a word while Ctrl is down. The cursor is there then. The word is underlined before that, if the text is code.
	EventHandler LinkClicked;

	//Only changes what is different, as one step to undo: the cursor and the marks stay where they are.
	void ReplaceText(const String &New);

	static String LineText(ScintillaEditor *pEditor, int iLine);	//Without the line break.

protected:
	virtual bool OnKeyDown(const KEYPRESS *pKey);
	virtual void OnMouseDown(const MOUSEEVENT *pMouse);
	virtual void OnMouseMove(const MOUSEEVENT *pMouse);
	virtual void OnMouseUp(const MOUSEEVENT *pMouse);
	virtual void OnMouseLeave(void);
	virtual void IndentLine(long iPosition, char *sText, int *pLength, int iSize);

private:
	long FindMatchingBrace(long iBrace);	//-1 if it has none, or if there is no brace.
	bool TypeClosingBrace(void);
	bool IsChoiceTyped(void);				//The selected item of the list is what is before the cursor.

	bool LinkAt(const MOUSEEVENT *pMouse, long *pStart, long *pLength);

	bool bHintKeys;
	int iHintDirection;
	long iPressedLink;		//Where the word starts that the button went down on, -1 for none.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
