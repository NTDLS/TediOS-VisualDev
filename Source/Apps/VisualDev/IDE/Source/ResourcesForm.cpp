////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCESFORM_CPP_
#define _VISUALDEV_RESOURCESFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourcesForm, see ResourcesForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/FormFiles/CodeFile.h"
#include "FileTools.h"
#include "IconForm.h"
#include "ResourceItemForm.h"
#include "ResourcesForm.h"
#include "VersionForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define PREVIEW_HEIGHT		84
#define PREVIEW_WIDTH		120

#define COLUMN_NAME			0
#define COLUMN_KIND			1
#define COLUMN_SIZE			2
#define COLUMN_VALUE		3

static const char * const gKindTexts[RESOURCE_COUNT + 1] = { "Image", "File", "String", "Icon" };
static const uint gKindIcons[RESOURCE_COUNT + 1] = { ICON_FILE, ICON_FILE, ICON_FILE, ICON_APPLICATION };

ResourcesForm::ResourcesForm(ResourceFile *pFile)
{
	this->pFile = pFile;
	this->Edited = *pFile;
	this->Fill(0);
	(void)this->Rows.Focus();
}

//The rows are the icons, and then the others.
int ResourcesForm::KindOfRow(int iRow, uint *pIndex)
{
	const uint uIcons = this->Edited.Icons.Count();
	if(iRow < 0 || iRow >= (int)(uIcons + this->Edited.Items.Count()))
	{
		return -1;
	}
	*pIndex = ((uint)iRow < uIcons) ? (uint)iRow : (uint)iRow - uIcons;
	return ((uint)iRow < uIcons) ? RESOURCE_ICON : this->Edited.Items[*pIndex].eKind;
}

void ResourcesForm::Fill(int iSelect)
{
	const int iRows = (int)(this->Edited.Icons.Count() + this->Edited.Items.Count());
	this->Rows.SetRowCount(iRows);
	for(int iRow = 0; iRow < iRows; iRow++)
	{
		uint uIndex;
		char sSize[32];
		const int iKind = this->KindOfRow(iRow, &uIndex);
		const bool bIcon = iKind == RESOURCE_ICON;
		const String &Value = bIcon ? this->Edited.Icons[uIndex] : this->Edited.Items[uIndex].Value;
		SYSFILEINFO File;
		const bool bThere = iKind == RESOURCE_STRING || FileSystem::GetFileInfo(this->Edited.FullPath(Value).Text(), &File);
		snprintf(sSize, sizeof(sSize), bThere ? "%llu" : "not found", (iKind == RESOURCE_STRING) ? (ui64)Value.Length() : bThere ? (ui64)File.uSize : 0ull);
		this->Rows.SetRowIcon(iRow, gKindIcons[iKind]);
		this->Rows.SetCell(iRow, COLUMN_NAME, bIcon ? "(the application)" : this->Edited.Items[uIndex].Name.Text());
		this->Rows.SetCell(iRow, COLUMN_KIND, gKindTexts[iKind]);
		this->Rows.SetCell(iRow, COLUMN_SIZE, sSize);
		String Line;
		for(const char *sText = Value.Text(); *sText; sText++)
		{
			Line += (*sText == '\n' || *sText == '\t') ? ' ' : *sText;
		}
		this->Rows.SetCell(iRow, COLUMN_VALUE, Line.Text());
	}
	this->Rows.SetSelectedRow((iSelect < iRows) ? iSelect : iRows - 1);
	this->Rows.EnsureVisible(this->Rows.SelectedRow());
	this->OnSelected(this);
}

void ResourcesForm::OnSelected(Component *pSender)
{
	uint uIndex;
	const int iKind = this->KindOfRow(this->Rows.SelectedRow(), &uIndex);
	this->EditButton.SetEnabled(iKind >= 0);
	this->RemoveButton.SetEnabled(iKind >= 0);
	String Text;
	this->Preview.SetImage(NULL);
	if(iKind == RESOURCE_ICON || iKind == RESOURCE_IMAGE)
	{
		const String Path = this->Edited.FullPath((iKind == RESOURCE_ICON) ? this->Edited.Icons[uIndex] : this->Edited.Items[uIndex].Value);
		if(this->Preview.Load(Path.Text()))
		{
			char sSize[48];
			const Image *pImage = this->Preview.GetImage();
			snprintf(sSize, sizeof(sSize), "%d x %d pixels", pImage->Width(), pImage->Height());
			this->Preview.SetSizeMode((pImage->Width() > PREVIEW_WIDTH || pImage->Height() > PREVIEW_HEIGHT) ? PICTURE_ZOOM : PICTURE_CENTER);
			Text = sSize;
		}
		else{
			Text = this->Preview.LoadErrorText();
		}
		Text += (iKind == RESOURCE_ICON) ? "\nExplore and the desktop display it for the application.\nAdd one for each size: 16 and 32 pixels, or more."
			: (String("\nResources::") + this->Edited.Items[uIndex].Name + ".GetImage()").Text();
	}
	else if(iKind == RESOURCE_FILE)
	{
		Text = String("Resources::") + this->Edited.Items[uIndex].Name + ".Data(), .Size() and .Text()";
	}
	else if(iKind == RESOURCE_STRING)
	{
		Text = String("Resources::") + this->Edited.Items[uIndex].Name;
	}
	this->Info.SetText(Text.Text());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ResourcesForm::AddFileOf(RESOURCEKIND eKind)
{
	OpenFileDialog Dialog;
	Dialog.SetDirectory(Files::Directory(this->Edited.Path).Text());
	if(Dialog.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	ResourceItem New;
	New.eKind = eKind;
	String Why;
	if(!FileTools::TakeFile(Dialog.FileName(), Files::Directory(this->Edited.Path), &New.Value, &Why))
	{
		this->Warn(Why.Text());
		return;
	}
	New.Name = ResourceFile::NameFor(New.Value);
	ResourceItemForm Form(&this->Edited, New, true);
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		this->Edited.Items.Add(Form.Item());
		this->Fill(this->Rows.RowCount());
	}
}

void ResourcesForm::OnAddString(Component *pSender)
{
	ResourceItem New;
	New.eKind = RESOURCE_STRING;
	ResourceItemForm Form(&this->Edited, New, true);
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		this->Edited.Items.Add(Form.Item());
		this->Fill(this->Rows.RowCount());
	}
}

void ResourcesForm::OnVersion(Component *pSender)
{
	VersionForm Form(&this->Edited);
	(void)Form.ShowDialog(this);
}

//One of each size. The files are copied to the project.
void ResourcesForm::OnAddIcon(Component *pSender)
{
	IconForm Form(Files::Directory(this->Edited.Path), String(), true);
	if(Form.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	const List<String> &Paths = Form.All();
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		const String Path = CodeFile::Replaced(Paths[uPath], '/', '\\'); //As in Icons.
		bool bThere = false;
		for(uint uIcon = 0; uIcon < this->Edited.Icons.Count(); uIcon++)
		{
			bThere = bThere || this->Edited.Icons[uIcon].IsSameName(Path.Text());
		}
		if(!bThere)
		{
			this->Edited.Icons.Add(Path);
		}
	}
	this->Fill((int)this->Edited.Icons.Count() - 1);
}

//An icon only has its file.
void ResourcesForm::OnEdit(Component *pSender)
{
	uint uIndex;
	const int iRow = this->Rows.SelectedRow();
	const int iKind = this->KindOfRow(iRow, &uIndex);
	if(iKind == RESOURCE_ICON)
	{
		OpenFileDialog Dialog;
		Dialog.SetDirectory(Files::Directory(this->Edited.FullPath(this->Edited.Icons[uIndex])).Text());
		Dialog.SetExtensions(".png");
		if(Dialog.ShowDialog(this) == DIALOG_OK)
		{
			String Why;
			if(!FileTools::TakeIcon(Dialog.FileName(), Files::Directory(this->Edited.Path), &this->Edited.Icons[uIndex], &Why))
			{
				this->Warn(Why.Text());
			}
			this->Fill(iRow);
		}
	}
	else if(iKind >= 0)
	{
		ResourceItemForm Form(&this->Edited, this->Edited.Items[uIndex], false);
		if(Form.ShowDialog(this) == DIALOG_OK)
		{
			this->Edited.Items[uIndex] = Form.Item();
			this->Fill(iRow);
		}
	}
}

//The file itself stays on the disk.
void ResourcesForm::OnRemove(Component *pSender)
{
	uint uIndex;
	const int iRow = this->Rows.SelectedRow();
	const int iKind = this->KindOfRow(iRow, &uIndex);
	List<String> Icons;
	List<ResourceItem> Items;
	for(uint uIcon = 0; uIcon < this->Edited.Icons.Count(); uIcon++)
	{
		if(iKind != RESOURCE_ICON || uIcon != uIndex)
		{
			Icons.Add(this->Edited.Icons[uIcon]);
		}
	}
	for(uint uItem = 0; uItem < this->Edited.Items.Count(); uItem++)
	{
		if(iKind < 0 || iKind == RESOURCE_ICON || uItem != uIndex)
		{
			Items.Add(this->Edited.Items[uItem]);
		}
	}
	this->Edited.Icons = Icons;
	this->Edited.Items = Items;
	this->Fill(iRow);
}

void ResourcesForm::OnOk(Component *pSender)
{
	*this->pFile = this->Edited;
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
