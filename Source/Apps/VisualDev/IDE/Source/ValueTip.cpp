////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_VALUETIP_CPP_
#define _VISUALDEV_VALUETIP_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ValueTip, see ValueTip.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "ValueTip.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_ROWS			16		//More than that scroll.
#define MIN_VALUE_WIDTH		120		//There has to be some room for typing another one.
#define MAX_NAME_WIDTH		280
#define MAX_VALUE_WIDTH		420
#define MAX_TYPE_WIDTH		220

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ValueTip::ValueTip(void)
{
	this->pEditor = NULL;
	this->iNameWidth = 0;
	this->iValueWidth = 0;
	this->iTypeWidth = 0;
	this->SetTabStop(false);	//The editor keeps the focus.
	this->SetHead(false);
	this->RowActivated.Add(this, &ValueTip::OnActivated);
	this->EditEnded.Add(this, &ValueTip::OnEditEnded);
}

void ValueTip::Show(CodeEditor *pEditor, long iStart, long iLength, Debugger *pTarget, const STACKFRAME *pFrame, const String &Expression, const String &Path, uint uLine)
{
	pEditor->HideTip();
	this->pEditor = pEditor;
	this->Expressions.Clear();
	this->Expressions.Add(Expression);
	this->Forget();
	this->SetFrame(pTarget, pFrame);
	this->SetPlace(Path, uLine);
	this->iNameWidth = 0;
	this->iValueWidth = MIN_VALUE_WIDTH;
	this->iTypeWidth = 0;
	this->ShowExpressions(this->Expressions, false);
	this->SetSelectedRow(-1);
	this->SetTopRow(0);
	this->Fit();
	pEditor->ShowTip(this, iStart, iLength);
}

void ValueTip::ShowAgain(void)
{
	this->ShowExpressions(this->Expressions, false);
	this->Fit();
}

//The width that is wanted, but it does not get smaller: then it would move away from the mouse.
static int Wider(int iNow, int iWanted, int iMaximum)
{
	iWanted = (iWanted > iMaximum) ? iMaximum : iWanted;
	return (iWanted > iNow) ? iWanted : iNow;
}

void ValueTip::Fit(void)
{
	this->iNameWidth = Wider(this->iNameWidth, this->WantedWidth(COLUMN_NAME), MAX_NAME_WIDTH);
	this->iValueWidth = Wider(this->iValueWidth, this->WantedWidth(COLUMN_VALUE), MAX_VALUE_WIDTH);
	this->iTypeWidth = Wider(this->iTypeWidth, this->WantedWidth(COLUMN_TYPE), MAX_TYPE_WIDTH);
	this->SetColumnWidth(COLUMN_NAME, this->iNameWidth);
	this->SetColumnWidth(COLUMN_TYPE, this->iTypeWidth);
	const int iRows = (this->RowCount() < MAX_ROWS) ? this->RowCount() : MAX_ROWS;
	this->SetSize(this->iNameWidth + this->iValueWidth + this->iTypeWidth + SCROLLBAR_SIZE + 2, this->WantedHeight(iRows));
	if(this->pEditor->HasTip(this))
	{
		this->pEditor->PlaceTip();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ValueTip::OnMouseDown(const MOUSEEVENT *pMouse)
{
	const int iRows = this->RowCount();
	ValueList::OnMouseDown(pMouse);
	if(this->RowCount() != iRows)
	{
		this->Fit(); //A row was opened or closed.
	}
}

void ValueTip::OnDoubleClick(void)
{
	const int iRows = this->RowCount();
	ValueList::OnDoubleClick();
	if(this->RowCount() != iRows)
	{
		this->Fit();
	}
}

//A double click on a name or a type.
void ValueTip::OnActivated(Component *pSender)
{
	const int iRow = this->SelectedRow();
	if(this->IsExpanded(iRow))
	{
		this->Collapse(iRow);
	}
	else{
		this->Expand(iRow);
	}
}

void ValueTip::OnEditEnded(Component *pSender)
{
	(void)this->pEditor->Focus();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
