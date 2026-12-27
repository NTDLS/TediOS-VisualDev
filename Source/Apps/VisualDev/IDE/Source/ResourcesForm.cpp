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
#include "../../Project/CodeFile.h"
#include "ResourcesForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MARGIN				12
#define BUTTON_WIDTH		110
#define BUTTON_HEIGHT		26
#define BUTTON_STEP			32
#define BOX_HEIGHT			24
#define PREVIEW_HEIGHT		84
#define PREVIEW_WIDTH		120

#define COLUMN_NAME			0
#define COLUMN_KIND			1
#define COLUMN_SIZE			2
#define COLUMN_VALUE		3

static const char * const gKindTexts[RESOURCE_COUNT + 1] = { "Image", "File", "String", "Icon" };
static const uint gKindIcons[RESOURCE_COUNT + 1] = { ICON_FILE, ICON_FILE, ICON_FILE, ICON_APPLICATION };

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//One resource.

ResourceItemForm::ResourceItemForm(const ResourceFile *pFile, const ResourceItem &Item, bool bNew)
	: DialogForm((String(bNew ? "New " : "") + ((Item.eKind == RESOURCE_IMAGE) ? "image" : (Item.eKind == RESOURCE_FILE) ? "file" : "string")).Text(), 480,
		(Item.eKind == RESOURCE_STRING) ? 270 : 164)
{
	const int iWidth = 480 - 2 * MARGIN;
	this->pFile = pFile;
	this->Edited = Item;
	this->OldName = bNew ? String() : Item.Name;
	this->AddLabel(this, &this->NameLabel, "Name, as the code has it after Resources::", MARGIN, MARGIN);
	this->AddText(this, &this->NameBox, MARGIN, 32, iWidth, Item.Name.Text());
	this->AddLabel(this, &this->ValueLabel, (Item.eKind == RESOURCE_STRING) ? "Text:" : "File, from the directory of " RESOURCES_FILE ":", MARGIN, 66);
	if(Item.eKind == RESOURCE_STRING)
	{
		this->TextBoxes.SetBounds(MARGIN, 86, iWidth, 270 - 86 - BUTTON_HEIGHT - 2 * MARGIN);
		(void)this->TextBoxes.LoadText(Item.Value.Text(), Item.Value.Length());
		this->Add(&this->TextBoxes);
	}
	else{
		this->AddText(this, &this->PathBox, MARGIN, 86, iWidth - 80 - MARGIN, Item.Value.Text());
		this->BrowseButton.SetText("&Browse...");
		this->BrowseButton.SetBounds(MARGIN + iWidth - 80, 86, 80, BOX_HEIGHT);
		this->BrowseButton.Click.Add(this, &ResourceItemForm::OnBrowse);
		this->Add(&this->BrowseButton);
	}
	this->AddOkCancel("OK");
	this->OkButton.Click.Add(this, &ResourceItemForm::OnOk);
	(void)this->NameBox.Focus();
	this->NameBox.SelectAll();
}

void ResourceItemForm::OnBrowse(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetDirectory(Files::Directory(this->pFile->FullPath(this->PathBox.Text())).Text());
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		this->PathBox.SetText(Files::Relative(Files::Directory(this->pFile->Path), Dialog.FileName()).Text());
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
//All of them.

ResourcesForm::ResourcesForm(ResourceFile *pFile) : DialogForm("Resources", 680, 440)
{
	this->pFile = pFile;
	this->Edited = *pFile;
	this->SetBorderStyle(FORMBORDER_SIZABLE);
	this->SetCanMaximize(true);
	this->SetMinimumSize(480, 360);
	this->List.AddColumn("Name", 150);
	this->List.AddColumn("Kind", 60);
	this->List.AddColumn("Size", 80, true);
	this->List.AddColumn("File or text", 0);
	this->List.SelectedRowChanged.Add(this, &ResourcesForm::OnSelected);
	this->List.RowActivated.Add(this, &ResourcesForm::OnEdit);
	this->Add(&this->List);

	const struct {
		Button *pButton;
		const char *sText;
		void (ResourcesForm::*pClick)(Component *);
	} Buttons[] = {
		{ &this->AddImageButton, "Add &image...", &ResourcesForm::OnAddImage },
		{ &this->AddFileButton, "Add &file...", &ResourcesForm::OnAddFile },
		{ &this->AddStringButton, "Add &string...", &ResourcesForm::OnAddString },
		{ &this->AddIconButton, "Add i&con...", &ResourcesForm::OnAddIcon },
		{ &this->EditButton, "&Edit...", &ResourcesForm::OnEdit },
		{ &this->RemoveButton, "&Remove", &ResourcesForm::OnRemove }
	};
	for(uint uButton = 0; uButton < sizeof(Buttons) / sizeof(Buttons[0]); uButton++)
	{
		Buttons[uButton].pButton->SetText(Buttons[uButton].sText);
		Buttons[uButton].pButton->SetSize(BUTTON_WIDTH, BUTTON_HEIGHT);
		Buttons[uButton].pButton->Click.Add(this, Buttons[uButton].pClick);
		this->Add(Buttons[uButton].pButton);
	}
	this->Preview.SetBorder(true);
	this->Preview.SetSizeMode(PICTURE_CENTER);
	this->Add(&this->Preview);
	this->Info.SetAutoSize(false);
	this->Add(&this->Info);
	this->AddOkCancel("OK");
	this->OkButton.SetAnchor(ANCHOR_RIGHT | ANCHOR_BOTTOM);
	this->StopButton.SetAnchor(ANCHOR_RIGHT | ANCHOR_BOTTOM);
	this->SetAcceptButton(NULL); //Enter is for the list.
	this->OkButton.Click.Add(this, &ResourcesForm::OnOk);
	this->OnResize();
	this->Fill(0);
	(void)this->List.Focus();
}

void ResourcesForm::OnResize(void)
{
	DialogForm::OnResize();
	const int iButtons = this->ClientWidth() - MARGIN - BUTTON_WIDTH;
	const int iBottom = this->ClientHeight() - 2 * MARGIN - BUTTON_HEIGHT;
	const int iPreview = iBottom - PREVIEW_HEIGHT;
	this->List.SetBounds(MARGIN, MARGIN, iButtons - 2 * MARGIN, iPreview - 2 * MARGIN);
	Button * const pButtons[] = { &this->AddImageButton, &this->AddFileButton, &this->AddStringButton, &this->AddIconButton, &this->EditButton, &this->RemoveButton };
	for(uint uButton = 0; uButton < sizeof(pButtons) / sizeof(pButtons[0]); uButton++)
	{
		pButtons[uButton]->SetLocation(iButtons, MARGIN + (int)uButton * BUTTON_STEP + ((uButton >= 4) ? MARGIN : 0));
	}
	this->Preview.SetBounds(MARGIN, iPreview, PREVIEW_WIDTH, PREVIEW_HEIGHT);
	this->Info.SetBounds(2 * MARGIN + PREVIEW_WIDTH, iPreview, this->ClientWidth() - 3 * MARGIN - PREVIEW_WIDTH, PREVIEW_HEIGHT);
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
	this->List.SetRowCount(iRows);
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
		this->List.SetRowIcon(iRow, gKindIcons[iKind]);
		this->List.SetCell(iRow, COLUMN_NAME, bIcon ? "(the application)" : this->Edited.Items[uIndex].Name.Text());
		this->List.SetCell(iRow, COLUMN_KIND, gKindTexts[iKind]);
		this->List.SetCell(iRow, COLUMN_SIZE, sSize);
		String Line;
		for(const char *sText = Value.Text(); *sText; sText++)
		{
			Line += (*sText == '\n' || *sText == '\t') ? ' ' : *sText;
		}
		this->List.SetCell(iRow, COLUMN_VALUE, Line.Text());
	}
	this->List.SetSelectedRow((iSelect < iRows) ? iSelect : iRows - 1);
	this->List.EnsureVisible(this->List.SelectedRow());
	this->OnSelected(this);
}

void ResourcesForm::OnSelected(Component *pSender)
{
	uint uIndex;
	const int iKind = this->KindOfRow(this->List.SelectedRow(), &uIndex);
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
	New.Value = Files::Relative(Files::Directory(this->Edited.Path), Dialog.FileName());
	New.Name = ResourceFile::NameFor(New.Value);
	ResourceItemForm Form(&this->Edited, New, true);
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		this->Edited.Items.Add(Form.Item());
		this->Fill(this->List.RowCount());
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
		this->Fill(this->List.RowCount());
	}
}

void ResourcesForm::OnAddIcon(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetDirectory(Files::Directory(this->Edited.Path).Text());
	Dialog.SetExtension(".png");
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		this->Edited.Icons.Add(Files::Relative(Files::Directory(this->Edited.Path), Dialog.FileName()));
		this->Fill((int)this->Edited.Icons.Count() - 1);
	}
}

//An icon only has its file.
void ResourcesForm::OnEdit(Component *pSender)
{
	uint uIndex;
	const int iRow = this->List.SelectedRow();
	const int iKind = this->KindOfRow(iRow, &uIndex);
	if(iKind == RESOURCE_ICON)
	{
		OpenFileDialog Dialog;
		Dialog.SetDirectory(Files::Directory(this->Edited.FullPath(this->Edited.Icons[uIndex])).Text());
		Dialog.SetExtension(".png");
		if(Dialog.ShowDialog(this) == DIALOG_OK)
		{
			this->Edited.Icons[uIndex] = Files::Relative(Files::Directory(this->Edited.Path), Dialog.FileName());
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
	const int iRow = this->List.SelectedRow();
	const int iKind = this->KindOfRow(iRow, &uIndex);
	::List<String> Icons;
	::List<ResourceItem> Items;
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
