////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEHOVER_CPP_
#define _VISUALDEV_CODEHOVER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeCompletion, the part that displays what a name is while the mouse rests on it. See CodeCompletion.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "CodeCompletion.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void CodeCompletion::SetDescribing(bool bOn)
{
	this->bDescribing = bOn;
	if(!bOn && !this->bAutomatic && !this->bChecking)
	{
		this->Restart();
	}
	this->WaitForIdle();
}

bool CodeCompletion::IsNameAtMouse(void)
{
	if(!this->pCurrent || !IsCode(this->pCurrent))
	{
		return false;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iPosition = pEditor->RestPosition();
	return iPosition >= 0 && TextDocument::IsWordChar((char)pEditor->Send(SCI_GETCHARAT, iPosition)) && !IsTextStyle(pEditor->Send(SCI_GETSTYLEAT, iPosition));
}

void CodeCompletion::CancelDescribe(void)
{
	this->uDescribeQuestion = 0;
	this->Server.CancelDescribe();
}

void CodeCompletion::DescribeAtMouse(void)
{
	if(!this->bDescribing || !this->IsNameAtMouse() || !this->Tell())
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iPosition = pEditor->RestPosition();
	const int iLine = (int)pEditor->Send(SCI_LINEFROMPOSITION, iPosition);
	this->uDescribeQuestion = this->Server.Describe(this->pCurrent->ServerPath, iLine, (int)(iPosition - pEditor->Send(SCI_POSITIONFROMLINE, iLine)));
}

void CodeCompletion::OnDescribed(Component *pSender)
{
	if(!this->uDescribeQuestion || this->Server.Answered() != this->uDescribeQuestion)
	{
		return;
	}
	this->uDescribeQuestion = 0;
	const CodeDescription &About = this->Server.Description();
	//The mouse or the user can have gone on.
	const long iRest = this->pCurrent ? this->pCurrent->Editor.RestPosition() : -1;
	if(iRest < 0 || About.Text.IsEmpty())
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	long iStart = pEditor->Send(SCI_POSITIONFROMLINE, About.iLine) + About.iColumn;
	long iEnd = pEditor->Send(SCI_POSITIONFROMLINE, About.iEndLine) + About.iEndColumn;
	if(iRest < iStart || iRest >= iEnd)
	{
		iStart = pEditor->Send(SCI_WORDSTARTPOSITION, iRest, true);
		iEnd = pEditor->Send(SCI_WORDENDPOSITION, iRest, true);
	}
	const EDITORHINT Tip = { About.Text.Text(), 0, 0, About.Note.Text() };
	pEditor->ShowTip(&Tip, iStart, iEnd - iStart);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
