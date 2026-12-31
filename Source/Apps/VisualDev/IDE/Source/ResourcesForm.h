////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCESFORM_H_
#define _VISUALDEV_RESOURCESFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourcesForm: Project, Resources. The version, images, files, strings and icons that are built into the application.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/FormFiles/ResourceFile.h"
#include "ResourcesFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define RESOURCE_ICON	RESOURCE_COUNT	//A row for a file of ResourceFile::Icons, which has no name.

class ResourcesForm : public ResourcesFormDesign {
public:
	ResourcesForm(ResourceFile *pFile);	//Only changed by OK.

private:
	void Fill(int iSelect);
	int KindOfRow(int iRow, uint *pIndex);	//RESOURCEKIND or RESOURCE_ICON, and its place in the list. -1 without a row.
	void AddFileOf(RESOURCEKIND eKind);
	void OnAddIcon(Component *pSender);
	void OnAddImage(Component *pSender) { this->AddFileOf(RESOURCE_IMAGE); }
	void OnAddFile(Component *pSender) { this->AddFileOf(RESOURCE_FILE); }
	void OnAddString(Component *pSender);
	void OnVersion(Component *pSender);
	void OnEdit(Component *pSender);
	void OnRemove(Component *pSender);
	void OnSelected(Component *pSender);
	void OnOk(Component *pSender);

	ResourceFile *pFile;
	ResourceFile Edited;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
