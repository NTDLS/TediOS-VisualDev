////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FINDDIALOG_CPP_
#define _VISUALDEV_FINDDIALOG_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FindDialog, see FindDialog.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "FindDialog.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define SMALL_HEIGHT	170		//Without the box to replace with.

FindDialog::FindDialog(FINDMODE eMode, FINDSETTINGS *pSettings, ScintillaEditor *pEditor)
{
	const bool bReplace = eMode == FINDMODE_REPLACE;
	this->eMode = eMode;
	this->pSettings = pSettings;
	this->pEditor = pEditor;
	this->FindBox.SetText(pSettings->Find.Text());
	this->ReplaceBox.SetText(pSettings->Replace.Text());
	this->CaseBox.SetChecked((pSettings->uFlags & FIND_CASE) != 0);
	this->WordBox.SetChecked((pSettings->uFlags & FIND_WORD) != 0);
	this->UpBox.SetChecked((pSettings->uFlags & FIND_UP) != 0);
	this->UpBox.SetVisible(eMode == FINDMODE_FIND);
	this->SystemBox.SetChecked(pSettings->bSystem);
	this->SystemBox.SetVisible(eMode == FINDMODE_FILES);
	this->ScopeBox.SetSelectedIndex(pSettings->eScope);
	this->ScopeBox.SetVisible(eMode == FINDMODE_FILES);
	this->ReplaceLabel.SetVisible(bReplace);
	this->ReplaceBox.SetVisible(bReplace);
	this->ReplaceButton.SetVisible(bReplace);
	this->AllButton.SetVisible(bReplace);
	if(!bReplace)
	{
		this->SetText((eMode == FINDMODE_FIND) ? "Find" : "Find in Files");
		this->SetClientSize(this->ClientWidth(), SMALL_HEIGHT);
		this->OkButton.SetText((eMode == FINDMODE_FIND) ? "Find next" : "Find");
		this->OkButton.SetLocation(this->AllButton.Bounds().iX, this->AllButton.Bounds().iY);
		this->StopButton.SetText("Cancel");
	}
	this->FindBox.SelectAll();
	(void)this->FindBox.Focus();
}

bool FindDialog::Take(void)
{
	this->pSettings->Find = this->FindBox.Text();
	this->pSettings->uFlags = (this->CaseBox.Checked() ? FIND_CASE : 0) | (this->WordBox.Checked() ? FIND_WORD : 0)
		| ((this->eMode == FINDMODE_FIND && this->UpBox.Checked()) ? FIND_UP : 0);
	if(this->eMode == FINDMODE_REPLACE)
	{
		this->pSettings->Replace = this->ReplaceBox.Text();
	}
	if(this->eMode == FINDMODE_FILES)
	{
		this->pSettings->bSystem = this->SystemBox.Checked();
		this->pSettings->eScope = (FINDSCOPE)this->ScopeBox.SelectedIndex();
	}
	return !this->pSettings->Find.IsEmpty();
}

bool FindDialog::FindNext(void)
{
	bool bWrapped;
	if(!this->pEditor->Find(this->pSettings->Find.Text(), &bWrapped, this->pSettings->uFlags))
	{
		this->Warn((String("\"") + this->pSettings->Find + "\" was not found.").Text());
		return false;
	}
	return true;
}

void FindDialog::OnOk(Component *pSender)
{
	if(!this->Take())
	{
		return;
	}
	if(this->eMode == FINDMODE_REPLACE)
	{
		(void)this->FindNext();
	}
	else{
		this->SetDialogResult(DIALOG_OK);
	}
}

//The selection if that is what was found, and then the next one.
void FindDialog::OnReplace(Component *pSender)
{
	if(!this->Take())
	{
		return;
	}
	char *sSelected = this->pEditor->SelectedText();
	const bool bFound = sSelected && ((this->pSettings->uFlags & FIND_CASE) ? this->pSettings->Find.Is(sSelected)
		: this->pSettings->Find.IsSameName(sSelected));
	free(sSelected);
	if(bFound)
	{
		this->pEditor->InsertText(this->pSettings->Replace.Text());
	}
	(void)this->FindNext();
}

void FindDialog::OnReplaceAll(Component *pSender)
{
	if(this->Take())
	{
		char sText[64];
		snprintf(sText, sizeof(sText), "Replaced: %d", this->pEditor->ReplaceAll(this->pSettings->Find.Text(), this->pSettings->Replace.Text(),
			this->pSettings->uFlags));
		MessageBox::Show(this, sText, this->Text(), MB_OK, ICON_INFORMATION);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
