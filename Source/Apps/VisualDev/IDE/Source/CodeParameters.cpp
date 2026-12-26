////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEPARAMETERS_CPP_
#define _VISUALDEV_CODEPARAMETERS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeCompletion, the part that displays the parameters of a function while it is called. See CodeCompletion.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "CodeCompletion.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_CALL_LENGTH		20000	//Bytes between the "(" and the cursor.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Like printf().
static bool HasMore(const CodeSignature &Signature)
{
	return InStr("...", Signature.Text.Text()) >= 0;
}

//Asking.

bool CodeCompletion::AskParameters(String *pWhy)
{
	if(!this->CanAsk(pWhy))
	{
		return false;
	}
	this->pCurrent->Editor.HideChoices();
	this->Forget();
	if(!this->AskForHint())
	{
		*pWhy = "clangd could not be started.";
		return false;
	}
	return true;
}

bool CodeCompletion::AskForHint(void)
{
	if(!this->Tell())
	{
		return false;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	//clangd finds no call from inside of a text, so ask at its start.
	long iPlace = pEditor->CursorPosition();
	if(this->IsInText())
	{
		const long iStyle = pEditor->Send(SCI_GETSTYLEAT, iPlace - 1);
		while(iPlace > 0 && pEditor->Send(SCI_GETSTYLEAT, iPlace - 1) == iStyle)
		{
			iPlace--;
		}
	}
	const int iLine = (int)pEditor->Send(SCI_LINEFROMPOSITION, iPlace);
	this->uHintQuestion = this->Server.AskParameters(this->pCurrent->ServerPath, iLine, (int)(iPlace - pEditor->Send(SCI_POSITIONFROMLINE, iLine)));
	return true;
}

void CodeCompletion::HideHint(void)
{
	this->uHintQuestion = 0;
	this->Server.CancelParameters();
	this->Selected = "";
	if(this->pCurrent)
	{
		this->pCurrent->Editor.HideHint();
	}
}

//Comes after each key. While there is a hint, all but the letters of a word can bring the cursor to another parameter, or out of the call.
void CodeCompletion::OnCursorMoved(Component *pSender)
{
	const char cTyped = this->cHintTyped;
	this->cHintTyped = '\0';
	if(!this->pCurrent || pSender != &this->pCurrent->Editor || !IsCode(this->pCurrent))
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const bool bOpen = pEditor->HasHint() || this->uHintQuestion;
	if(pEditor->Send(SCI_GETSELECTIONS) > 1)
	{
		this->HideHint();
	}
	else if(bOpen ? !TextDocument::IsWordChar(cTyped) : (this->bAutomatic && cTyped && IndexOf("(,{<", cTyped) >= 0 && !this->IsInText()))
	{
		(void)this->AskForHint();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The answer.

void CodeCompletion::OnParametersFound(Component *pSender)
{
	if(!this->pCurrent || !this->uHintQuestion || this->Server.Answered() != this->uHintQuestion)
	{
		return;
	}
	this->uHintQuestion = 0;
	this->Signatures = this->Server.Signatures();
	this->iParameter = this->Server.Parameter();
	if(!this->Signatures.Count() || !this->pCurrent->Editor.Focused())
	{
		this->HideHint();
		return;
	}
	//The one that the user selected, or else the first one that has so many parameters.
	int iFits = -1;
	int iSelected = -1;
	for(uint uSignature = 0; uSignature < this->Signatures.Count(); uSignature++)
	{
		const CodeSignature &Signature = this->Signatures[uSignature];
		const bool bEnough = (int)Signature.Parameters.Count() > this->iParameter || HasMore(Signature);
		iFits = (iFits < 0 && bEnough) ? (int)uSignature : iFits;
		iSelected = Signature.Text.Is(this->Selected.Text()) ? (int)uSignature : iSelected;
	}
	this->iSignature = (iSelected >= 0) ? iSelected : (iFits >= 0) ? iFits : 0;
	this->DisplayHint();
}

long CodeCompletion::FindCall(char cOpen)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iCursor = pEditor->CursorPosition();
	const bool bTemplate = cOpen == '<';
	int iDepth = 0;
	(void)this->IsInText(); //Gives the text its styles.
	for(long iPlace = iCursor - 1; iPlace >= 0 && iPlace > iCursor - MAX_CALL_LENGTH; iPlace--)
	{
		const char cChar = (char)pEditor->Send(SCI_GETCHARAT, iPlace);
		if(IndexOf("()[]{}<>", cChar) < 0 || IsTextStyle(pEditor->Send(SCI_GETSTYLEAT, iPlace)))
		{
			continue;
		}
		if(IndexOf(")]}", cChar) >= 0 || (bTemplate && cChar == '>'))
		{
			iDepth++;
		}
		else if(cChar != '>' && (cChar != '<' || bTemplate))
		{
			if(iDepth == 0 && (cChar == cOpen || (!bTemplate && cChar == '{')))
			{
				long iName = iPlace;
				while(iName > 0 && IndexOf(" \t", (char)pEditor->Send(SCI_GETCHARAT, iName - 1)) >= 0)
				{
					iName--;
				}
				return pEditor->Send(SCI_WORDSTARTPOSITION, iName, true);
			}
			iDepth -= (iDepth > 0) ? 1 : 0;
		}
	}
	return iCursor;
}

void CodeCompletion::DisplayHint(void)
{
	const CodeSignature &Signature = this->Signatures[this->iSignature];
	const bool bMore = this->Signatures.Count() > 1;
	char sCount[48] = "";
	if(bMore)
	{
		snprintf(sCount, sizeof(sCount), "%d of %u   ", this->iSignature + 1, this->Signatures.Count());
	}
	const String Text = String(sCount) + Signature.Text;
	EDITORHINT Hint;
	Hint.sText = Text.Text();
	Hint.sNote = Signature.Note.IsEmpty() ? NULL : Signature.Note.Text();
	Hint.iMarked = 0;
	Hint.iMarkedLength = 0;
	const int iParameters = (int)Signature.Parameters.Count();
	const bool bRest = iParameters > 0 && this->iParameter >= iParameters && HasMore(Signature);
	const int iMarked = bRest ? iParameters - 1 : this->iParameter;	//The "..." is for all that follow.
	if(iMarked < iParameters)
	{
		Hint.iMarked = strlen(sCount) + Signature.Parameters[iMarked].iStart;
		Hint.iMarkedLength = Signature.Parameters[iMarked].iLength;
	}
	const String Name = Signature.Text.From(Signature.iName);
	const int iRound = IndexOf(Name.Text(), '(');
	this->pCurrent->Editor.SetHintKeys(bMore);
	this->pCurrent->Editor.ShowHint(&Hint, this->FindCall((iRound < 0 && IndexOf(Name.Text(), '<') >= 0) ? '<' : '('));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//More than one function has this name.

void CodeCompletion::SelectSignature(int iDirection)
{
	const int iCount = (int)this->Signatures.Count();
	if(this->pCurrent && iCount > 1)
	{
		this->iSignature = (this->iSignature + iDirection + iCount) % iCount;
		this->Selected = this->Signatures[this->iSignature].Text;
		this->DisplayHint();
	}
}

void CodeCompletion::OnHintStep(Component *pSender)
{
	if(this->pCurrent && pSender == &this->pCurrent->Editor)
	{
		this->SelectSignature(this->pCurrent->Editor.HintDirection());
	}
}

void CodeCompletion::OnHintClicked(Component *pSender)
{
	if(this->pCurrent && pSender == &this->pCurrent->Editor)
	{
		this->SelectSignature(1);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
