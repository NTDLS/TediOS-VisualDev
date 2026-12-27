////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OWNCONTROLFORM_CPP_
#define _VISUALDEV_OWNCONTROLFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    OwnControlForm, see OwnControlForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "Common/FormFiles/CodeFile.h"
#include "Common/FormFiles/ControlTypes.h"
#include "OwnControlForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

OwnControlForm::OwnControlForm(void)
{
	(void)this->ClassBox.Focus();
}

void OwnControlForm::OnTyped(Component *pSender)
{
	if(this->Suggested.Is(this->HeaderBox.Text()))
	{
		this->Suggested = this->Class().IsEmpty() ? String() : this->Class() + ".h";
		this->HeaderBox.SetText(this->Suggested.Text());
	}
}

void OwnControlForm::OnOk(Component *pSender)
{
	if(!CodeFile::IsName(this->ClassBox.Text()) || ControlTypes::Find(this->ClassBox.Text()) || this->Header().IsEmpty())
	{
		this->Warn("The class needs a name like ClockFace, that no control of the Forms library has, and its header.");
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
