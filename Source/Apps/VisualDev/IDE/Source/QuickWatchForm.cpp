////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_QUICKWATCHFORM_CPP_
#define _VISUALDEV_QUICKWATCHFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    QuickWatchForm, see QuickWatchForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "QuickWatchForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

QuickWatchForm::QuickWatchForm(const String &Expression, Debugger *pTarget, const STACKFRAME *pFrame)
{
	this->ExpressionBox.SetText(Expression.Text());
	this->Value.SetFrame(pTarget, pFrame);
	this->Value.ValueChanged.Add(this, &QuickWatchForm::OnCalculate);
	(void)this->ExpressionBox.Focus();
	this->ExpressionBox.SelectAll();
	this->Calculate();
}

//An expression that changes something does that only once: then it is the variable that is displayed.
void QuickWatchForm::Calculate(void)
{
	List<String> Expressions;
	const String Text = this->ExpressionBox.Text();
	if(!Text.IsEmpty())
	{
		Expressions.Add(Text);
	}
	this->Value.ShowExpressions(Expressions, false, true);
	if(this->Value.RowCount() && !this->Value.IsExpanded(0))
	{
		this->Value.Expand(0);
	}
}

void QuickWatchForm::OnAdd(Component *pSender)
{
	this->Chosen = this->ExpressionBox.Text();
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
