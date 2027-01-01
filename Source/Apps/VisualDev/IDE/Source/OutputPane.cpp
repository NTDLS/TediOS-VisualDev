////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OUTPUTPANE_CPP_
#define _VISUALDEV_OUTPUTPANE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    OutputPane, see OutputPane.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "OutputPane.h"
#include "CodeEditor.h"
#include "Resources.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_LINES		20000	//Of an application that prints without an end: then the first half goes.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The styles of the lines.
enum LINESTYLE {
	LINESTYLE_TEXT = 0,
	LINESTYLE_ERROR,
	LINESTYLE_WARNING,
	LINESTYLE_TITLE
};

static bool Has(const char *sText, const char *sFind)
{
	const uint uFind = strlen(sFind);
	for(; *sText; sText++)
	{
		if(strncmp(sText, sFind, uFind) == 0)
		{
			return true;
		}
	}
	return false;
}

OutputView::OutputView(void)
{
	this->bColors = false;
	this->Send(SCI_SETUNDOCOLLECTION, false);
	this->SetReadOnly(true);
	this->SetStyleColors(LINESTYLE_ERROR, COLOR_ERROR);
	this->SetStyleColors(LINESTYLE_WARNING, COLOR_SYNTAX_NAME);
	this->SetStyleColors(LINESTYLE_TITLE, COLOR_SYNTAX_KEYWORD);
}

void OutputView::ClearText(void)
{
	this->SetReadOnly(false);
	this->Send(SCI_CLEARALL);
	this->Send(SCI_SETSCROLLWIDTH, 1);
	this->SetReadOnly(true);
}

void OutputView::Append(const char *sText)
{
	this->SetReadOnly(false);
	if(this->LineCount() > MAX_LINES)
	{
		this->Send(SCI_DELETERANGE, 0, this->Send(SCI_POSITIONFROMLINE, this->LineCount() / 2));
	}
	const int iFirst = this->LineCount() - 1; //It can go on with a line that has no end yet.
	this->Send(SCI_APPENDTEXT, strlen(sText), sText);
	this->SetReadOnly(true);
	if(this->bColors)
	{
		this->ColorLines(iFirst);
	}
	this->Select(this->Length(), this->Length());
}

void OutputView::ColorLines(int iFirst)
{
	this->Send(SCI_STARTSTYLING, this->Send(SCI_POSITIONFROMLINE, iFirst));
	for(int iLine = iFirst; iLine < this->LineCount(); iLine++)
	{
		const String Line = CodeEditor::LineText(this, iLine);
		const char *sText = Line.Text();
		(void)OutputPane::ReadNumberOf(&sText);
		const LINESTYLE eStyle = (Has(Line.Text(), "error: ") || Has(Line.Text(), "undefined reference to")) ? LINESTYLE_ERROR
			: Has(Line.Text(), "warning: ") ? LINESTYLE_WARNING : (strncmp(sText, "----", 4) == 0 || strncmp(sText, "====", 4) == 0) ? LINESTYLE_TITLE : LINESTYLE_TEXT;
		this->Send(SCI_SETSTYLING, this->Send(SCI_LINELENGTH, iLine), eStyle);
	}
}

void OutputView::OnDoubleClick(void)
{
	ScintillaEditor::OnDoubleClick();
	this->LineActivated.Raise(this);
}

bool OutputView::OnKeyDown(const KEYPRESS *pKey)
{
	if(pKey->uKey == KEY_RETURN)
	{
		this->LineActivated.Raise(this);
		return true;
	}
	return ScintillaEditor::OnKeyDown(pKey);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

OutputPane::OutputPane(void)
{
	static const char * const gNames[OUTPUT_COUNT] = { "Output", "Debug", "Find in Files" };
	this->CopyItem = this->Menu.Add("&Copy", this, &OutputPane::OnCopy);
	this->CopyItem->SetImage(Resources::CopyItem.GetImage());
	this->ClearItem = this->Menu.Add("C&lear", this, &OutputPane::OnClear);
	this->ClearItem->SetImage(Resources::ClearItem.GetImage());
	this->Menu.Opening.Add(this, &OutputPane::OnMenu);
	this->Errors.Rows()->SetContextMenu(&this->Menu);
	this->Tabs.SetTabStop(false);
	this->Add(&this->Tabs);
	(void)this->Tabs.Add("Error List");
	this->Add(&this->Errors);
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		(void)this->Tabs.Add(gNames[iTab]);
		this->Views[iTab].SetVisible(false);
		this->Views[iTab].LineActivated.Add(this, &OutputPane::OnActivated);
		this->Views[iTab].SetContextMenu(&this->Menu);
		this->Add(&this->Views[iTab]);
	}
	this->Views[OUTPUT_BUILD].SetColors(true);
	this->Tabs.SelectedIndexChanged.Add(this, &OutputPane::OnTab);
	this->Tabs.Click.Add(this, &OutputPane::OnTabClick);
}

void OutputPane::OnResize(void)
{
	Control::OnResize();
	this->Tabs.SetBounds(0, 0, this->Width() - OUTPUT_TOGGLE_WIDTH, TABSTRIP_HEIGHT);
	this->Errors.SetBounds(0, TABSTRIP_HEIGHT, this->Width(), this->Height() - TABSTRIP_HEIGHT);
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		this->Views[iTab].SetBounds(0, TABSTRIP_HEIGHT, this->Width(), this->Height() - TABSTRIP_HEIGHT);
	}
}

void OutputPane::SetTextFont(const Font *pFont)
{
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		this->Views[iTab].SetFont(pFont);
	}
}

void OutputPane::OnTab(Component *pSender)
{
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		this->Views[iTab].SetVisible(iTab == this->Current());
	}
	this->Errors.SetVisible(this->Current() == OUTPUT_ERRORS);
}

void OutputPane::OnMenu(Component *pSender)
{
	const bool bAny = (this->Current() == OUTPUT_ERRORS) ? this->Errors.Entries().Count() > 0 : this->Views[this->Current()].Length() > 0;
	this->CopyItem->SetEnabled(bAny);
	this->ClearItem->SetEnabled(bAny);
}

//The selected text, or all of it without a selection.
void OutputPane::OnCopy(Component *pSender)
{
	if(this->Current() == OUTPUT_ERRORS)
	{
		const String Rows = this->Errors.CopyText();
		(void)Clipboard::SetText(Rows.Text(), Rows.Length());
		return;
	}
	OutputView *pView = &this->Views[this->Current()];
	long iLength = 0;
	char *pText = pView->HasSelection() ? pView->SelectedText(&iLength) : pView->Text(&iLength);
	if(pText)
	{
		(void)Clipboard::SetText(pText, (uint)iLength);
		free(pText);
	}
}

void OutputPane::OnClear(Component *pSender)
{
	if(this->Current() == OUTPUT_ERRORS)
	{
		this->Errors.ClearEntries();
		this->ErrorsCleared.Raise(this);
		return;
	}
	this->Views[this->Current()].ClearText();
}

void OutputPane::Show(OUTPUTTAB eTab)
{
	this->Tabs.SetSelectedIndex((eTab == OUTPUT_ERRORS) ? 0 : eTab + 1);
}

String OutputPane::Line(OUTPUTTAB eTab, int iLine)
{
	return (iLine >= 0 && iLine < this->LineCount(eTab)) ? CodeEditor::LineText(&this->Views[eTab], iLine) : String();
}

void OutputPane::SelectLine(OUTPUTTAB eTab, int iLine)
{
	OutputView *pView = &this->Views[eTab];
	pView->Select(pView->Send(SCI_GETLINEENDPOSITION, iLine), pView->Send(SCI_POSITIONFROMLINE, iLine)); //The cursor at the start, so that the start can be seen.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static bool ReadNumber(const char **psText, int *pOut)
{
	const char *sText = *psText;
	*pOut = 0;
	while(*sText >= '0' && *sText <= '9' && *pOut < 100000000)
	{
		*pOut = *pOut * 10 + *sText++ - '0';
	}
	const bool bAny = sText != *psText;
	*psText = sText;
	return bAny;
}

uint OutputPane::ReadNumberOf(const char **psText)
{
	const char *sText = *psText;
	int iNumber = 0;
	if(!ReadNumber(&sText, &iNumber) || *sText != '>')
	{
		return 0;
	}
	*psText = sText + 1;
	return iNumber;
}

//The text is what comes after the word that says what it is.
bool OutputPane::ReadError(const String &Line, ERRORENTRY *pOut)
{
	static const struct {
		const char *sFind;
		bool bError;
		uint uSkip;			//Of sFind: the rest is a part of the text.
	} gKinds[] = {
		{ ": warning: ", false, 11 }, { ": fatal error: ", true, 15 }, { ": error: ", true, 9 }, { ": undefined reference to ", true, 2 },
		{ ": multiple definition of ", true, 2 }, { ": cannot find ", true, 2 }
	};
	const char *sText = Line.Text();
	(void)ReadNumberOf(&sText);
	if(strncmp(sText, "error: ", 7) == 0)
	{
		pOut->bError = true;
		pOut->Text = sText + 7;
		pOut->Path = String();
		pOut->iLine = pOut->iColumn = 0;
		return true;
	}
	for(uint uKind = 0; uKind < sizeof(gKinds) / sizeof(gKinds[0]); uKind++)
	{
		const int iFound = InStr(gKinds[uKind].sFind, sText);
		if(iFound >= 0)
		{
			OUTPUTPLACE Place;
			const bool bPlace = FindPlace(Line, &Place);
			pOut->bError = gKinds[uKind].bError;
			pOut->Text = sText + iFound + gKinds[uKind].uSkip;
			pOut->Path = bPlace ? Place.Path : String();
			pOut->iLine = bPlace ? Place.iLine : 0;
			pOut->iColumn = bPlace ? Place.iColumn : 0;
			return true;
		}
	}
	return false;
}

//gcc says "In file included from Main.cpp:3," and the linker "C:\Apps\Ld.bxe: Main.cpp:12: undefined ...". So the place can be the first or the
//	second part.
bool OutputPane::FindPlace(const String &Line, OUTPUTPLACE *pOut)
{
	const char *sText = Line.Text();
	(void)ReadNumberOf(&sText);
	while(*sText == ' ')
	{
		sText++;
	}
	static const char * const gBefore[] = { "In file included from ", "from " };
	for(uint uBefore = 0; uBefore < 2; uBefore++)
	{
		sText += (strncmp(sText, gBefore[uBefore], strlen(gBefore[uBefore])) == 0) ? strlen(gBefore[uBefore]) : 0;
	}
	pOut->bWarning = Has(sText, ": warning: ");
	pOut->bError = !pOut->bWarning && (Has(sText, "error: ") || Has(sText, ": undefined reference to ") || Has(sText, ": multiple definition of "));
	for(int iPart = 0; iPart < 2; iPart++)
	{
		const char *sEnd = sText;
		while(*sEnd && !(*sEnd == ':' && sEnd != sText + 1)) //Not the one of a disk.
		{
			sEnd++;
		}
		if(!*sEnd)
		{
			return false;
		}
		const char *sNumber = sEnd + 1;
		if(sEnd != sText && ReadNumber(&sNumber, &pOut->iLine) && pOut->iLine > 0)
		{
			pOut->Path = String(sText, (uint)(sEnd - sText));
			pOut->iColumn = 0;
			if(*sNumber == ':')
			{
				sNumber++;
				(void)ReadNumber(&sNumber, &pOut->iColumn);
			}
			return true;
		}
		sText = sEnd + 1;
		while(*sText == ' ')
		{
			sText++;
		}
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
