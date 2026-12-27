////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROJECTPANE_CPP_
#define _VISUALDEV_PROJECTPANE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ProjectPane, see ProjectPane.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "Common/Forms/Menu.h"
#include "Common/BuildTools/Files.h"
#include "ProjectPane.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The level of a node says what it is, and its tag which one.
PROJECTITEM ProjectPane::ItemOf(TreeNode *pNode, uint *pFolder, uint *pFile)
{
	if(!pNode)
	{
		return ITEM_NONE;
	}
	const int iLevel = pNode->Level();
	if(pFolder && iLevel > 0)
	{
		TreeNode *pOwner = pNode;
		while(pOwner->Level() > 1)
		{
			pOwner = pOwner->Parent();
		}
		*pFolder = (uint)(size_t)pOwner->Tag();
	}
	if(pFile && iLevel > 1)
	{
		*pFile = (uint)(size_t)((iLevel == 2) ? pNode : pNode->Parent())->Tag();
	}
	return (iLevel == 0) ? ITEM_PROJECT : (iLevel == 1) ? ITEM_FOLDER : (iLevel == 2) ? ITEM_FILE : ITEM_MADE;
}

PROJECTITEM ProjectPane::Selected(uint *pFolder, uint *pFile)
{
	return ItemOf(this->SelectedNode(), pFolder, pFile);
}

uint ProjectPane::SelectedMade(void)
{
	return (uint)(size_t)this->SelectedNode()->Tag();
}

bool ProjectPane::DropFolder(uint *pFolder)
{
	const PROJECTITEM eItem = ItemOf(this->DropNode(), pFolder, NULL);
	return eItem == ITEM_FOLDER || eItem == ITEM_FILE || eItem == ITEM_MADE;
}

bool ProjectPane::OnKeyDown(const KEYPRESS *pKey)
{
	return (this->GetContextMenu() && this->GetContextMenu()->HandleShortcut(pKey)) || TreeView::OnKeyDown(pKey);
}

TreeNode *ProjectPane::FolderNode(uint uFolder)
{
	TreeNode *pRoot = this->FirstNode();
	TreeNode *pFolder = pRoot ? pRoot->FirstChild() : NULL;
	while(pFolder && (uint)(size_t)pFolder->Tag() != uFolder)
	{
		pFolder = pFolder->Next();
	}
	return pFolder;
}

void ProjectPane::SelectFile(uint uFolder, uint uFile)
{
	TreeNode *pFolder = this->FolderNode(uFolder);
	for(TreeNode *pFile = pFolder ? pFolder->FirstChild() : NULL; pFile; pFile = pFile->Next())
	{
		if((uint)(size_t)pFile->Tag() == uFile)
		{
			this->SetSelectedNode(pFile);
			return;
		}
	}
}

void ProjectPane::SelectFolder(uint uFolder)
{
	this->SetSelectedNode(this->FolderNode(uFolder));
}

bool ProjectPane::FileNextTo(uint *pFile)
{
	TreeNode *pSelected = this->SelectedNode();
	if(ItemOf(pSelected, NULL, NULL) != ITEM_FILE)
	{
		return false;
	}
	TreeNode *pOther = pSelected->Next();
	for(TreeNode *pBefore = pSelected->Parent()->FirstChild(); !pOther && pBefore != pSelected; pBefore = pBefore->Next())
	{
		if(pBefore->Next() == pSelected)
		{
			pOther = pBefore;
		}
	}
	return ItemOf(pOther, NULL, pFile) == ITEM_FILE;
}

typedef struct _tag_File_Place {
	String Name;
	uint uFile;
} FILEPLACE;

static int CompareFiles(const FILEPLACE &First, const FILEPLACE &Second)
{
	return CompareNames(First.Name.Text(), Second.Name.Text());
}

//A name can be in more than one folder.
static String OpenName(TreeNode *pFolder, const String &File)
{
	return String(pFolder->Text()) + "\\" + File;
}

void ProjectPane::Fill(const Project *pProject)
{
	StringSet Closed(true);
	StringSet Opened(true);
	TreeNode *pOld = this->FirstNode();
	for(TreeNode *pFolder = pOld ? pOld->FirstChild() : NULL; pFolder; pFolder = pFolder->Next())
	{
		if(!pFolder->Expanded() && pFolder->HasChildren())
		{
			(void)Closed.Add(pFolder->Text());
		}
		for(TreeNode *pFile = pFolder->FirstChild(); pFile; pFile = pFile->Next())
		{
			if(pFile->Expanded() && pFile->HasChildren())
			{
				(void)Opened.Add(OpenName(pFolder, pFile->Text()).Text());
			}
		}
	}

	this->Clear();
	if(!pProject->IsOpen())
	{
		return;
	}
	TreeNode *pRoot = this->TreeView::Add(pProject->Name.Text(), NULL, ICON_APPLICATION);
	for(uint uFolder = 0; uFolder < pProject->Folders.Count(); uFolder++)
	{
		const ProjectFolder &Folder = pProject->Folders[uFolder];
		TreeNode *pFolder = pRoot->Add(Folder.Name.Text(), (void *)(size_t)uFolder, ICON_DIRECTORY);
		List<FILEPLACE> Sorted;
		for(uint uFile = 0; uFile < Folder.Files.Count(); uFile++)
		{
			FILEPLACE Place;
			Place.Name = Files::Name(Folder.Files[uFile]);
			Place.uFile = uFile;
			Sorted.Add(Place);
		}
		Sorted.Sort(CompareFiles);
		for(uint uFile = 0; uFile < Sorted.Count(); uFile++)
		{
			TreeNode *pFile = pFolder->Add(Sorted[uFile].Name.Text(), (void *)(size_t)Sorted[uFile].uFile, ICON_FILE);
			const List<String> Made = pProject->MadeFrom(Folder.Files[Sorted[uFile].uFile]);
			for(uint uMade = 0; uMade < Made.Count(); uMade++)
			{
				(void)pFile->Add(Files::Name(Made[uMade]).Text(), (void *)(size_t)uMade, ICON_FILE);
			}
			if(Made.Count() && Opened.Has(OpenName(pFolder, Sorted[uFile].Name).Text()))
			{
				pFile->Expand();
			}
		}
		if(!Closed.Has(Folder.Name.Text()))
		{
			pFolder->Expand();
		}
	}
	pRoot->Expand();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
