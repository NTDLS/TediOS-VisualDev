////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROJECTPANE_H_
#define _VISUALDEV_PROJECTPANE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ProjectPane: the project at the left, with its folders and files. It only displays them: the form changes the project, and calls Fill() again.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/TreeView.h"
#include "Common/CodeTools/Project.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum PROJECTITEM {
	ITEM_NONE = 0,
	ITEM_PROJECT,
	ITEM_FOLDER,
	ITEM_FILE,
	ITEM_MADE		//What is made from the file that it is below, like MainFormDesign.h.
};

class ProjectPane : public TreeView {
public:
	void Fill(const Project *pProject);			//Folders that were closed stay closed, and files that were open stay open.
	PROJECTITEM Selected(uint *pFolder = NULL, uint *pFile = NULL);	//For ITEM_MADE, pFile is the file that it is made from.
	uint SelectedMade(void);					//Which one of Project::MadeFrom(), for ITEM_MADE.
	bool DropFolder(uint *pFolder);				//Where something is dragged to: the folder, or that of the file. False if it is on none.
	void SelectFile(uint uFolder, uint uFile);
	void SelectFolder(uint uFolder);
	bool FileNextTo(uint *pFile);				//The file below the selected one, or else above it. False if the folder has no other.

protected:
	virtual bool OnKeyDown(const KEYPRESS *pKey);	//Also the keys of its menu.

private:
	static PROJECTITEM ItemOf(TreeNode *pNode, uint *pFolder, uint *pFile);
	TreeNode *FolderNode(uint uFolder);
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
