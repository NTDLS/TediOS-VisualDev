////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_VERSIONFORM_CPP_
#define _VISUALDEV_VERSIONFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    VersionForm, see VersionForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "VersionForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

VersionForm::VersionForm(ResourceFile *pFile)
{
	this->pFile = pFile;
	this->NumberBox.SetText(pFile->HasVersion() ? pFile->VersionNumber.Text() : "1.0.0");
	this->NameBox.SetText(pFile->VersionName.Text());
	this->PublisherBox.SetText(pFile->Publisher.Text());
	this->DescriptionBox.SetText(pFile->Description.Text());
	this->UrlBox.SetText(pFile->Url.Text());
	(void)this->NumberBox.Focus();
}

void VersionForm::OnOk(Component *pSender)
{
	const String Number(this->NumberBox.Text());
	const String Name(this->NameBox.Text());
	if(!ResourceFile::IsVersionNumber(Number.Text()) || Name.IsEmpty())
	{
		this->Warn("A version needs a number like 1.0.0, and a name.");
		return;
	}
	this->pFile->VersionNumber = Number;
	this->pFile->VersionName = Name;
	this->pFile->Publisher = this->PublisherBox.Text();
	this->pFile->Description = this->DescriptionBox.Text();
	this->pFile->Url = this->UrlBox.Text();
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
