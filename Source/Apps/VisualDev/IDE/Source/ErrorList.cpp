////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_ERRORLIST_CPP_
#define _VISUALDEV_ERRORLIST_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ErrorList, see ErrorList.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "ErrorList.h"
#include "Resources.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define BAR_HEIGHT		28		//Of the filters above the rows.
#define SCOPE_WIDTH		140
#define COUNT_WIDTH		110

enum ERRORCOLUMN {
	COLUMN_TEXT = 0,
	COLUMN_PROJECT,
	COLUMN_FILE,
	COLUMN_LINE
};

ErrorList::ErrorList(void)
{
	this->pKnown = new StringSet(true);
	this->uErrors = 0;
	(void)this->Scope.Add("Entire solution");
	(void)this->Scope.Add("Current project");
	(void)this->Scope.Add("Current file");
	this->Scope.SetSelectedIndex(ERRORSCOPE_SOLUTION);
	this->Errors.SetChecked(true);
	this->Warnings.SetChecked(true);
	this->Scope.SelectedIndexChanged.Add(this, &ErrorList::OnFilter);
	this->Errors.CheckedChanged.Add(this, &ErrorList::OnFilter);
	this->Warnings.CheckedChanged.Add(this, &ErrorList::OnFilter);
	(void)this->View.AddColumn("Description", 0);
	(void)this->View.AddColumn("Project", 120);
	(void)this->View.AddColumn("File", 150);
	(void)this->View.AddColumn("Line", 50, true);
	this->View.SetSort(-1, false);
	this->View.SetMultiSelect(true);
	this->View.RowActivated.Add(this, &ErrorList::OnRow);
	this->View.SortClicked.Add(this, &ErrorList::OnSort);
	this->Add(&this->Scope);
	this->Add(&this->Errors);
	this->Add(&this->Warnings);
	this->Add(&this->View);
	this->ShowCounts();
}

ErrorList::~ErrorList(void)
{
	delete this->pKnown;
}

void ErrorList::OnResize(void)
{
	Control::OnResize();
	this->Scope.SetBounds(2, 2, SCOPE_WIDTH, BAR_HEIGHT - 4);
	this->Errors.SetBounds(SCOPE_WIDTH + 14, 2, COUNT_WIDTH, BAR_HEIGHT - 4);
	this->Warnings.SetBounds(SCOPE_WIDTH + 14 + COUNT_WIDTH, 2, COUNT_WIDTH, BAR_HEIGHT - 4);
	this->View.SetBounds(0, BAR_HEIGHT, this->Width(), this->Height() - BAR_HEIGHT);
}

void ErrorList::ClearEntries(void)
{
	this->All.Clear();
	delete this->pKnown;
	this->pKnown = new StringSet(true);
	this->uErrors = 0;
	this->ShowEntries();
}

void ErrorList::ShowCounts(void)
{
	char sText[48];
	const uint uWarnings = this->All.Count() - this->uErrors;
	snprintf(sText, sizeof(sText), "%u error%s", this->uErrors, (this->uErrors == 1) ? "" : "s");
	this->Errors.SetText(sText);
	snprintf(sText, sizeof(sText), "%u warning%s", uWarnings, (uWarnings == 1) ? "" : "s");
	this->Warnings.SetText(sText);
}

void ErrorList::AddEntry(const ERRORENTRY &New)
{
	char sPlace[48];
	snprintf(sPlace, sizeof(sPlace), ":%d:%d:", New.iLine, New.iColumn);
	if(this->pKnown->Add((New.Path + sPlace + New.Text).Text()))
	{
		this->All.Add(New);
		this->uErrors += New.bError ? 1 : 0;
	}
}

void ErrorList::SetCurrent(const String &Project, const String &Path)
{
	const bool bOther = !this->CurrentProject.Is(Project.Text()) || !this->CurrentPath.Is(Path.Text());
	this->CurrentProject = Project;
	this->CurrentPath = Path;
	if(bOther && this->Scope.SelectedIndex() != ERRORSCOPE_SOLUTION)
	{
		this->ShowEntries();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct _tag_Error_Row {
	const ERRORENTRY *pEntry;
	uint uEntry;
	int iColumn;	//To sort by.
	bool bDown;
} ERRORROW;

static int CompareRows(const ERRORROW &First, const ERRORROW &Second)
{
	int iOrder = 0;
	switch(First.iColumn)
	{
		case COLUMN_TEXT:
			iOrder = CompareNames(First.pEntry->Text.Text(), Second.pEntry->Text.Text());
			break;
		case COLUMN_PROJECT:
			iOrder = CompareNames(First.pEntry->Project.Text(), Second.pEntry->Project.Text());
			break;
		case COLUMN_FILE:
			iOrder = CompareNames(First.pEntry->Path.Text(), Second.pEntry->Path.Text());
			break;
		case COLUMN_LINE:
			iOrder = First.pEntry->iLine - Second.pEntry->iLine;
			break;
	}
	return First.bDown ? -iOrder : iOrder;
}

//Without sorting they are in the order of the build, the errors first.
void ErrorList::ShowEntries(void)
{
	List<ERRORROW> Rows;
	for(int iErrors = 1; iErrors >= 0; iErrors--)
	{
		for(uint uEntry = 0; uEntry < this->All.Count(); uEntry++)
		{
			const ERRORENTRY &Entry = this->All[uEntry];
			const int iScope = this->Scope.SelectedIndex();
			if(Entry.bError != (iErrors != 0) || !(Entry.bError ? this->Errors : this->Warnings).Checked()
				|| (iScope == ERRORSCOPE_PROJECT && !Entry.Project.IsSameName(this->CurrentProject.Text()))
				|| (iScope == ERRORSCOPE_DOCUMENT && !Entry.Path.IsSameName(this->CurrentPath.Text())))
			{
				continue;
			}
			ERRORROW Row = { &Entry, uEntry, this->View.SortColumn(), this->View.SortDown() };
			Rows.Add(Row);
		}
	}
	Rows.Sort(CompareRows);
	const uint uSelected = this->View.RowTag(this->View.SelectedRow());
	this->View.SetRowCount(Rows.Count());
	for(uint uRow = 0; uRow < Rows.Count(); uRow++)
	{
		const ERRORENTRY &Entry = *Rows[uRow].pEntry;
		char sLine[16] = "";
		if(Entry.iLine)
		{
			snprintf(sLine, sizeof(sLine), "%d", Entry.iLine);
		}
		this->View.SetRowTag(uRow, Rows[uRow].uEntry + 1);
		this->View.SetRowImage(uRow, (Entry.bError ? Resources::ErrorRow : Resources::WarningRow).GetImage());
		this->View.SetCell(uRow, COLUMN_TEXT, Entry.Text.Text());
		this->View.SetCell(uRow, COLUMN_PROJECT, Entry.Project.Text());
		this->View.SetCell(uRow, COLUMN_FILE, Files::Name(Entry.Path).Text());
		this->View.SetCell(uRow, COLUMN_LINE, sLine);
	}
	this->View.SelectTag(uSelected);
	this->ShowCounts();
}

const ERRORENTRY *ErrorList::SelectedEntry(void)
{
	const uint uTag = this->View.RowTag(this->View.SelectedRow());
	return (uTag && uTag <= this->All.Count()) ? &this->All[uTag - 1] : NULL;
}

String ErrorList::CopyText(void)
{
	const bool bAll = this->View.SelectedCount() == 0;
	String Text;
	for(int iRow = 0; iRow < this->View.RowCount(); iRow++)
	{
		const uint uTag = this->View.RowTag(iRow);
		if((!bAll && !this->View.IsSelected(iRow)) || !uTag || uTag > this->All.Count())
		{
			continue;
		}
		const ERRORENTRY &Entry = this->All[uTag - 1];
		if(!Entry.Path.IsEmpty())
		{
			char sPlace[32] = "";
			if(Entry.iLine)
			{
				snprintf(sPlace, sizeof(sPlace), ":%d:%d", Entry.iLine, Entry.iColumn);
			}
			Text += Entry.Path;
			Text += sPlace;
			Text += ": ";
		}
		Text += Entry.bError ? "error: " : "warning: ";
		Text += Entry.Text;
		Text += "\n";
	}
	return Text;
}

const ERRORENTRY *ErrorList::Step(int iStep)
{
	const int iCount = this->View.RowCount();
	if(!iCount)
	{
		return NULL;
	}
	const int iNow = this->View.SelectedRow();
	this->View.SetSelectedRow((iNow < 0) ? ((iStep > 0) ? 0 : iCount - 1) : (iNow + iStep + iCount) % iCount);
	this->View.EnsureVisible(this->View.SelectedRow());
	return this->SelectedEntry();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
