////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCEITEMFORM_CPP_
#define _VISUALDEV_RESOURCEITEMFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourceItemForm, see ResourceItemForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/FormFiles/CodeFile.h"
#include "FileTools.h"
#include "ResourceItemForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define FILE_HEIGHT		164		//Of the form without the box for text.

ResourceItemForm::ResourceItemForm(const ResourceFile *pFile, const ResourceItem &Item, bool bNew)
{
	static const char * const gKinds[RESOURCE_COUNT] = { "image", "file", "string" };
	const bool bString = Item.eKind == RESOURCE_STRING;
	this->pFile = pFile;
	this->Edited = Item;
	this->OldName = bNew ? String() : Item.Name;
	this->SetText((String(bNew ? "New " : "") + gKinds[Item.eKind]).Text());
	this->NameBox.SetText(Item.Name.Text());
	this->TextBoxes.SetVisible(bString);
	this->PathBox.SetVisible(!bString);
	this->BrowseButton.SetVisible(!bString);
	if(bString)
	{
		(void)this->TextBoxes.LoadText(Item.Value.Text(), Item.Value.Length());
	}
	else{
		this->SetClientSize(this->ClientWidth(), FILE_HEIGHT);
		this->ValueLabel.SetText("File, from the directory of " RESOURCES_FILE ":");
		this->PathBox.SetText(Item.Value.Text());
	}
	(void)this->NameBox.Focus();
	this->NameBox.SelectAll();
}

void ResourceItemForm::OnBrowse(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetDirectory(Files::Directory(this->pFile->FullPath(this->PathBox.Text())).Text());
	String Path;
	String Why;
	if(Dialog.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	if(FileTools::TakeFile(Dialog.FileName(), Files::Directory(this->pFile->Path), &Path, &Why))
	{
		this->PathBox.SetText(Path.Text());
	}
	else{
		this->Warn(Why.Text());
	}
}

void ResourceItemForm::OnOk(Component *pSender)
{
	const String Name = this->NameBox.Text();
	if(!CodeFile::IsName(Name.Text()))
	{
		this->Warn("The name must be one that C++ can have: letters, digits and _, starting with a letter, and no word of the language.");
		return;
	}
	if(!Name.Is(this->OldName.Text()) && this->pFile->HasName(Name.Text()))
	{
		this->Warn((Name + " is there already. Images, files and strings share their names.").Text());
		return;
	}
	if(this->Edited.eKind == RESOURCE_STRING)
	{
		TextDocument *pText = this->TextBoxes.Document();
		String Value;
		for(int iLine = 0; iLine < pText->LineCount(); iLine++)
		{
			Value += iLine ? "\n" : "";
			Value += String(pText->LineText(iLine), pText->LineLength(iLine));
		}
		this->Edited.Value = Value;
	}
	else{
		const String Path = this->PathBox.Text();
		if(Path.IsEmpty() || !Files::Exists(this->pFile->FullPath(Path)))
		{
			this->Warn("This file does not exist.");
			return;
		}
		this->Edited.Value = Path;
	}
	this->Edited.Name = Name;
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
