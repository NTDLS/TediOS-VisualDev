////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEEDITOR_CPP_
#define _VISUALDEV_CODEEDITOR_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeEditor, see CodeEditor.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"
#include "Common/Scintilla/Original/lexilla/include/SciLexer.h"

#include "CodeEditor.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static bool IsBlank(char cChar)
{
	return cChar == ' ' || cChar == '\t';
}

CodeEditor::CodeEditor(void)
{
	this->SetMarks(true);
	this->bHintKeys = false;
	this->iHintDirection = 1;
	this->iPressedLink = -1;
}

String CodeEditor::LineText(ScintillaEditor *pEditor, int iLine)
{
	const long iStart = pEditor->Send(SCI_POSITIONFROMLINE, iLine);
	const long iLength = pEditor->Send(SCI_GETLINEENDPOSITION, iLine) - iStart;
	const char *pText = (iLength > 0) ? (const char *)pEditor->Send(SCI_GETRANGEPOINTER, iStart, iLength) : NULL;
	return pText ? String(pText, (uint)iLength) : String();
}

void CodeEditor::ReplaceText(const String &New)
{
	long iLength = 0;
	char *pOld = this->Text(&iLength);
	if(!pOld)
	{
		return;
	}
	const char *pNew = New.Text();
	const long iNew = New.Length();
	const long iShorter = (iNew < iLength) ? iNew : iLength;
	long iStart = 0;
	while(iStart < iShorter && pOld[iStart] == pNew[iStart])
	{
		iStart++;
	}
	long iEnd = 0;		//How many are the same at the end.
	while(iEnd < iShorter - iStart && pOld[iLength - 1 - iEnd] == pNew[iNew - 1 - iEnd])
	{
		iEnd++;
	}
	free(pOld);
	if(iStart < iLength || iStart < iNew)
	{
		this->Send(SCI_BEGINUNDOACTION);
		this->Send(SCI_SETTARGETRANGE, iStart, iLength - iEnd);
		this->Send(SCI_REPLACETARGET, iNew - iEnd - iStart, pNew + iStart);
		this->Send(SCI_ENDUNDOACTION);
	}
}

void CodeEditor::GoToPlace(int iLine, int iColumn)
{
	const long iPosition = this->Send(SCI_POSITIONFROMLINE, iLine) + iColumn;
	const long iEnd = this->Send(SCI_GETLINEENDPOSITION, iLine);
	this->GoToLine(iLine);
	this->Send(SCI_GOTOPOS, (iPosition < iEnd) ? iPosition : iEnd);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Blocks.

//Braces in strings and comments do not count: Scintilla only looks at those with the same style.
long CodeEditor::FindMatchingBrace(long iBrace)
{
	const long iStyled = this->Send(SCI_GETENDSTYLED);
	if(iStyled <= iBrace || iStyled < this->Length())
	{
		//What was not displayed yet has no styles. The other one of a "}" is before it.
		const bool bBefore = IndexOf(")}]", (char)this->Send(SCI_GETCHARAT, iBrace)) >= 0;
		this->Send(SCI_COLOURISE, iStyled, bBefore ? iBrace + 1 : -1L);
	}
	return this->Send(SCI_BRACEMATCH, iBrace, 0);
}

bool CodeEditor::GoToMatchingBrace(void)
{
	const long iCursor = this->CursorPosition();
	long iOther = this->FindMatchingBrace(iCursor);
	if(iOther < 0 && iCursor > 0)
	{
		iOther = this->FindMatchingBrace(iCursor - 1);
	}
	if(iOther >= 0)
	{
		this->Select(iOther, iOther);
	}
	return iOther >= 0;
}

//One tab more after a "{", or as many spaces.
void CodeEditor::IndentLine(long iPosition, char *sText, int *pLength, int iSize)
{
	do
	{
		iPosition--;
	} while(iPosition >= 0 && IsBlank((char)this->Send(SCI_GETCHARAT, iPosition)));
	if(iPosition >= 0 && this->Send(SCI_GETCHARAT, iPosition) == '{' && *pLength < iSize)
	{
		if(this->Send(SCI_GETUSETABS))
		{
			sText[(*pLength)++] = '\t';
			return;
		}
		for(long iSpaces = this->Send(SCI_GETTABWIDTH); iSpaces > 0 && *pLength < iSize; iSpaces--)
		{
			sText[(*pLength)++] = ' ';
		}
	}
}

void CodeEditor::TrimLines(void)
{
	this->Send(SCI_BEGINUNDOACTION);
	for(int iLine = 0; iLine < this->LineCount(); iLine++)
	{
		const String Line = LineText(this, iLine);
		uint uLength = Line.Length();
		while(uLength && IsBlank(Line.Text()[uLength - 1]))
		{
			uLength--;
		}
		if(uLength < Line.Length())
		{
			this->Send(SCI_DELETERANGE, this->Send(SCI_POSITIONFROMLINE, iLine) + uLength, (long)(Line.Length() - uLength));
		}
	}
	this->Send(SCI_ENDUNDOACTION);
}

//The first one in its line gets the indentation of the line with its "{".
bool CodeEditor::TypeClosingBrace(void)
{
	if(this->HasSelection() || this->ReadOnly() || this->Overwrite() || this->Send(SCI_GETSELECTIONS) > 1)
	{
		return false;
	}
	const int iLine = this->CursorLine();
	const long iStart = this->Send(SCI_POSITIONFROMLINE, iLine);
	const long iCursor = this->CursorPosition();
	const String Before = LineText(this, iLine).Start((uint)(iCursor - iStart));
	for(uint uChar = 0; uChar < Before.Length(); uChar++)
	{
		if(!IsBlank(Before.Text()[uChar]))
		{
			return false;
		}
	}
	this->Send(SCI_BEGINUNDOACTION);
	this->InsertText("}"); //It must be there to look for the other one.
	const long iOpen = this->FindMatchingBrace(iCursor);
	const int iOpenLine = (iOpen >= 0) ? (int)this->Send(SCI_LINEFROMPOSITION, iOpen) : iLine;
	if(iOpenLine < iLine)
	{
		const String Open = LineText(this, iOpenLine);
		uint uIndent = 0;
		while(IsBlank(Open.Text()[uIndent]))
		{
			uIndent++;
		}
		const String Indent = Open.Start(uIndent);
		if(!Before.Is(Indent.Text()))
		{
			this->Send(SCI_SETSEL, iStart, iCursor + 1);
			this->InsertText((Indent + "}").Text());
		}
	}
	this->Send(SCI_ENDUNDOACTION);
	return true;
}

bool CodeEditor::IsChoiceTyped(void)
{
	const long iCursor = this->CursorPosition();
	const long iStart = this->Send(SCI_WORDSTARTPOSITION, iCursor, true);
	const long iLength = this->Send(SCI_AUTOCGETCURRENTTEXT);
	const char *pWord = (iStart < iCursor) ? (const char *)this->Send(SCI_GETRANGEPOINTER, iStart, iCursor - iStart) : NULL;
	char *sChoice = (char *)malloc(iLength + 1);
	if(sChoice)
	{
		this->Send(SCI_AUTOCGETCURRENTTEXT, 0, (long)sChoice);
	}
	const bool bSame = pWord && sChoice && iLength == iCursor - iStart && strncmp(pWord, sChoice, iLength) == 0;
	free(sChoice);
	return bSame;
}

bool CodeEditor::OnKeyDown(const KEYPRESS *pKey)
{
	this->SetLink(0, 0);
	if(pKey->cCharacter == '}' && !(pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT)) && this->TypeClosingBrace())
	{
		return true;
	}
	if(pKey->uKey == KEY_RETURN && this->HasChoices() && this->IsChoiceTyped())
	{
		this->HideChoices(); //There is nothing left to choose, so it is for a new line.
	}
	if((pKey->uKey == KEY_ARROWUP || pKey->uKey == KEY_ARROWDOWN) && !(pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT | KEYMOD_SHIFT))
		&& this->bHintKeys && this->HasHint() && !this->HasChoices())
	{
		this->iHintDirection = (pKey->uKey == KEY_ARROWDOWN) ? 1 : -1;
		this->HintStep.Raise(this);
		return true;
	}
	return ScintillaEditor::OnKeyDown(pKey);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Links: a word of the code, while Ctrl is down.

bool CodeEditor::LinkAt(const MOUSEEVENT *pMouse, long *pStart, long *pLength)
{
	if((pMouse->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT | KEYMOD_SHIFT)) != KEYMOD_CTRL || this->Send(SCI_GETLEXER) != SCLEX_CPP)
	{
		return false;
	}
	const long iPosition = this->PositionAt(pMouse->iX, pMouse->iY);
	if(iPosition < 0 || !TextDocument::IsWordChar((char)this->Send(SCI_GETCHARAT, iPosition)))
	{
		return false;
	}
	*pStart = this->Send(SCI_WORDSTARTPOSITION, iPosition, true);
	*pLength = this->Send(SCI_WORDENDPOSITION, iPosition, true) - *pStart;
	const char cFirst = (char)this->Send(SCI_GETCHARAT, *pStart);
	return *pLength > 0 && !(cFirst >= '0' && cFirst <= '9');
}

void CodeEditor::OnMouseDown(const MOUSEEVENT *pMouse)
{
	long iStart;
	long iLength;
	this->iPressedLink = ((pMouse->uChanged & MOUSEBUTTON_LEFT) && this->LinkAt(pMouse, &iStart, &iLength)) ? iStart : -1;
	if(this->iPressedLink < 0)
	{
		ScintillaEditor::OnMouseDown(pMouse); //With Ctrl it would start a selection.
	}
}

void CodeEditor::OnMouseMove(const MOUSEEVENT *pMouse)
{
	long iStart = 0;
	long iLength = 0;
	if(pMouse->uButtons || !this->LinkAt(pMouse, &iStart, &iLength))
	{
		iLength = 0;
	}
	this->SetLink(iStart, iLength);
	if(this->iPressedLink < 0)
	{
		ScintillaEditor::OnMouseMove(pMouse);
	}
}

void CodeEditor::OnMouseUp(const MOUSEEVENT *pMouse)
{
	const long iPressed = this->iPressedLink;
	if(iPressed < 0 || !(pMouse->uChanged & MOUSEBUTTON_LEFT))
	{
		ScintillaEditor::OnMouseUp(pMouse);
		return;
	}
	long iStart;
	long iLength;
	this->iPressedLink = -1;
	this->SetLink(0, 0);
	if(this->LinkAt(pMouse, &iStart, &iLength) && iStart == iPressed)
	{
		(void)this->Focus();
		this->Send(SCI_GOTOPOS, this->PositionAt(pMouse->iX, pMouse->iY));
		this->LinkClicked.Raise(this);
	}
}

void CodeEditor::OnMouseLeave(void)
{
	this->SetLink(0, 0);
	ScintillaEditor::OnMouseLeave();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Words.

//The word that ends or starts at the column, or goes through it.
static void FindWord(const char *pText, int iColumn, int *pStart, int *pEnd)
{
	*pStart = *pEnd = iColumn;
	while(*pStart > 0 && TextDocument::IsWordChar(pText[*pStart - 1]))
	{
		(*pStart)--;
	}
	while(pText[*pEnd] && TextDocument::IsWordChar(pText[*pEnd]))
	{
		(*pEnd)++;
	}
}

String CodeEditor::WordAtCursor(void)
{
	if(this->HasSelection())
	{
		char *sSelected = this->SelectedText();
		const String Selected(sSelected ? sSelected : "");
		free(sSelected);
		return (IndexOf(Selected.Text(), '\n') < 0) ? Selected : String();
	}
	const int iLine = this->CursorLine();
	const String Line = LineText(this, iLine);
	int iStart;
	int iEnd;
	FindWord(Line.Text(), (int)(this->CursorPosition() - this->Send(SCI_POSITIONFROMLINE, iLine)), &iStart, &iEnd);
	return String(Line.Text() + iStart, (uint)(iEnd - iStart));
}

bool CodeEditor::IncludeAtCursor(String *pName, bool *pSystem)
{
	const String Line = LineText(this, this->CursorLine());
	const char *sText = Line.Text();
	while(IsBlank(*sText))
	{
		sText++;
	}
	if(*sText++ != '#')
	{
		return false;
	}
	while(IsBlank(*sText))
	{
		sText++;
	}
	if(strncmp(sText, "include", 7) != 0)
	{
		return false;
	}
	for(sText += 7; IsBlank(*sText); sText++)
	{
	}
	*pSystem = *sText == '<';
	if(*sText != '<' && *sText != '"')
	{
		return false;
	}
	const int iEnd = IndexOf(sText + 1, (*sText == '<') ? '>' : '"');
	if(iEnd <= 0)
	{
		return false;
	}
	*pName = String();
	for(int iChar = 1; iChar <= iEnd; iChar++)
	{
		*pName += (sText[iChar] == '/') ? '\\' : sText[iChar];
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//Where the expression starts that ends with the word at iStart: with what is before a member.
static int FindExpression(const char *pText, int iStart)
{
	for(;;)
	{
		int iAt = iStart;
		if(iAt >= 2 && ((pText[iAt - 2] == '-' && pText[iAt - 1] == '>') || (pText[iAt - 2] == ':' && pText[iAt - 1] == ':')))
		{
			iAt -= 2;
		}
		else if(iAt >= 1 && pText[iAt - 1] == '.')
		{
			iAt--;
		}
		else{
			break;
		}
		//An index belongs to the word before it.
		if(iAt > 0 && pText[iAt - 1] == ']')
		{
			int iOpen = 0;
			do
			{
				iAt--;
				iOpen += (pText[iAt] == ']') ? 1 : (pText[iAt] == '[') ? -1 : 0;
			} while(iAt > 0 && iOpen > 0);
		}
		int iWord = iAt;
		while(iWord > 0 && TextDocument::IsWordChar(pText[iWord - 1]))
		{
			iWord--;
		}
		if(iWord == iAt)
		{
			break; //Something else, like the result of a function.
		}
		iStart = iWord;
	}
	return iStart;
}

String CodeEditor::ExpressionAtCursor(void)
{
	const String Word = this->WordAtCursor();
	if(Word.IsEmpty() || this->HasSelection())
	{
		return Word;
	}
	const int iLine = this->CursorLine();
	const String Line = LineText(this, iLine);
	const char *pText = Line.Text();
	int iStart;
	int iEnd;
	FindWord(pText, (int)(this->CursorPosition() - this->Send(SCI_POSITIONFROMLINE, iLine)), &iStart, &iEnd);
	iStart = FindExpression(pText, iStart);
	return String(pText + iStart, iEnd - iStart);
}

String CodeEditor::ExpressionAtMouse(long *pStart, long *pLength)
{
	const long iPosition = this->RestPosition();
	const long iFrom = this->Send(SCI_GETSELECTIONSTART);
	const long iTo = this->Send(SCI_GETSELECTIONEND);
	*pStart = iFrom;
	*pLength = iTo - iFrom;
	if(iPosition < 0)
	{
		return String();
	}
	if(iPosition >= iFrom && iPosition < iTo)
	{
		return this->WordAtCursor();
	}
	const int iLine = (int)this->Send(SCI_LINEFROMPOSITION, iPosition);
	const long iLineStart = this->Send(SCI_POSITIONFROMLINE, iLine);
	const String Line = LineText(this, iLine);
	int iStart;
	int iEnd;
	FindWord(Line.Text(), (int)(iPosition - iLineStart), &iStart, &iEnd);
	*pStart = iLineStart + iStart;
	*pLength = iEnd - iStart;
	iStart = FindExpression(Line.Text(), iStart);
	//What the member belongs to can be in the line before.
	long iBefore = iLineStart + iStart - 1;
	while(iBefore >= 0 && (IsBlank((char)this->Send(SCI_GETCHARAT, iBefore)) || IndexOf("\r\n", (char)this->Send(SCI_GETCHARAT, iBefore)) >= 0))
	{
		iBefore--;
	}
	const char cBefore = (iBefore >= 0) ? (char)this->Send(SCI_GETCHARAT, iBefore) : '\0';
	const char cFirst = (iBefore > 0) ? (char)this->Send(SCI_GETCHARAT, iBefore - 1) : '\0';
	if(cBefore == '.' || (cBefore == '>' && cFirst == '-') || (cBefore == ':' && cFirst == ':'))
	{
		return String();
	}
	return String(Line.Text() + iStart, (uint)(iEnd - iStart));
}

void CodeEditor::ToggleBookmark(void)
{
	const int iLine = this->CursorLine();
	this->SetMark(iLine, this->Mark(iLine) ^ LINEMARK_BOOKMARK);
}

bool CodeEditor::GoToBookmark(bool bForward)
{
	const int iLine = this->CursorLine();
	int iFound = (bForward || iLine > 0) ? this->FindMark(iLine + (bForward ? 1 : -1), LINEMARK_BOOKMARK, bForward) : -1;
	if(iFound < 0)
	{
		iFound = this->FindMark(bForward ? 0 : this->LineCount() - 1, LINEMARK_BOOKMARK, bForward);
	}
	if(iFound >= 0)
	{
		this->GoToLine(iFound);
	}
	return iFound >= 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
