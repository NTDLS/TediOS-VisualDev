////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_SOLUTIONTREE_H_
#define _VISUALDEV_SOLUTIONTREE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SolutionTree: the Solution Explorer at the left, with the projects and what is in their directories. It only displays them: the form changes the
        disk or a project, and calls Fill() again. What was open and selected stays so.
    The files of a project are only added when it is opened, so that a solution with many projects is there at once.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/TreeView.h"
#include "Common/CodeTools/Solution.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum TREEITEMKIND {
	ITEM_NONE = 0,
	ITEM_SOLUTION,
	ITEM_SOLUTIONFILE,		//A file next to the .vdsln file.
	ITEM_PROJECT,
	ITEM_DIRECTORY,
	ITEM_FILE,
	ITEM_LINK,				//A file outside of the directory of its project.
	ITEM_MADE				//What is made from the file that it is below, like MainFormDesign.h.
};

class TreeItem {
public:
	TreeItem(TREEITEMKIND eKind, const String &Path, int iProject) : eKind(eKind), Path(Path), iProject(iProject) { }

	TREEITEMKIND eKind;
	String Path;			//Complete.
	int iProject;			//In the solution, -1 for none.
};

class SolutionTree : public TreeView {
public:
	SolutionTree(void);
	virtual ~SolutionTree(void);

	void SetSolution(Solution *pSolution) { this->pSolution = pSolution; }
	void Fill(void);
	void SetFilter(const char *sFilter);		//Only files and projects with this in their name. "" for all.
	bool IsFiltered(void) const { return !this->Filter.IsEmpty(); }
	void CollapseAll(void);						//All but the solution itself.

	const TreeItem *Selected(void);				//NULL if nothing is.
	const TreeItem *DropItem(void) { return ItemOf(this->DropNode()); }
	bool SelectPath(const String &Path);		//Opens what it is in. False if it is not displayed.
	bool SelectFirstMatch(void);				//Of the filter. False without one.
	bool SelectNext(void);						//The one below the selected one or above it, before that is deleted.
	List<String> OpenPaths(void);				//Of the nodes that are open.
	void SetOpenPaths(const List<String> &Paths);

	EventHandler RenameKey;						//F2 and Del.
	EventHandler DeleteKey;

protected:
	virtual bool OnKeyDown(const KEYPRESS *pKey);
	virtual bool TakesKey(const KEYPRESS *pKey);	//F2 is also a key of a menu.

private:
	SolutionTree(const SolutionTree &);
	SolutionTree &operator=(const SolutionTree &);

	static const TreeItem *ItemOf(TreeNode *pNode) { return pNode ? (const TreeItem *)pNode->Tag() : NULL; }
	TreeNode *AddItem(TreeNode *pParent, const String &Text, const Image *pImage, TREEITEMKIND eKind, const String &Path, int iProject);
	void AddProject(TreeNode *pParent, uint uProject);
	void AddFiles(TreeNode *pProject, uint uProject);
	void AddFile(TreeNode *pParent, const Project &From, uint uProject, const String &Relative, bool bLink);
	void AddSolutionFiles(TreeNode *pRoot);
	bool IsWanted(const String &Name) const;	//By the filter.
	static const Image *ImageOf(const String &Path);
	void ReadOpen(TreeNode *pFirst, StringSet *pOut);
	void OpenAgain(TreeNode *pFirst, const StringSet &Open);
	TreeNode *FindPath(const String &Path);
	void OnExpanding(Component *pSender);

	Solution *pSolution;
	String Filter;
	List<String> OpenBefore;	//What was open before there was a filter.
	List<TreeItem *> Items;		//Of all nodes.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
