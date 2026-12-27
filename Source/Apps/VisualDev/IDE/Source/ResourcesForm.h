////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCESFORM_H_
#define _VISUALDEV_RESOURCESFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourcesForm: the icon, images, files and strings that are compiled into the application, see ../../Project/ResourceFile.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Dialogs.h"
#include "../../Project/ResourceFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define RESOURCE_ICON	RESOURCE_COUNT	//A row for a file of ResourceFile::Icons, which has no name.

//One of them: its name, and the file or the text.
class ResourceItemForm : public DialogForm {
public:
	ResourceItemForm(const ResourceFile *pFile, const ResourceItem &Item, bool bNew);
	const ResourceItem &Item(void) const { return this->Edited; }	//After DIALOG_OK.

private:
	void OnBrowse(Component *pSender);
	void OnOk(Component *pSender);

	const ResourceFile *pFile;
	ResourceItem Edited;
	String OldName;				//It can stay as it is. Empty for a new one.
	Label NameLabel;
	TextBox NameBox;
	Label ValueLabel;
	TextBox PathBox;
	Button BrowseButton;
	TextEditor TextBoxes;		//For a string: it can have several lines.
};

class ResourcesForm : public DialogForm {
public:
	ResourcesForm(ResourceFile *pFile);	//Only changed by OK.

protected:
	virtual void OnResize(void);

private:
	void Fill(int iSelect);
	int KindOfRow(int iRow, uint *pIndex);	//RESOURCEKIND or RESOURCE_ICON, and its place in the list. -1 without a row.
	void AddFileOf(RESOURCEKIND eKind);
	void OnAddIcon(Component *pSender);
	void OnAddImage(Component *pSender) { this->AddFileOf(RESOURCE_IMAGE); }
	void OnAddFile(Component *pSender) { this->AddFileOf(RESOURCE_FILE); }
	void OnAddString(Component *pSender);
	void OnEdit(Component *pSender);
	void OnRemove(Component *pSender);
	void OnSelected(Component *pSender);
	void OnOk(Component *pSender);

	ResourceFile *pFile;
	ResourceFile Edited;
	ListView List;
	Button AddIconButton;
	Button AddImageButton;
	Button AddFileButton;
	Button AddStringButton;
	Button EditButton;
	Button RemoveButton;
	Picture Preview;
	Label Info;					//What the picture is.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
