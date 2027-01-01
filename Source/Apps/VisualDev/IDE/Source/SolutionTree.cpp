////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_SOLUTIONTREE_CPP_
#define _VISUALDEV_SOLUTIONTREE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SolutionTree, see SolutionTree.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/FormFiles/FormFile.h"
#include "Common/FormFiles/ResourceFile.h"
#include "Common/Forms/Menu.h"
#include "Resources.h"
#include "SolutionTree.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

SolutionTree::SolutionTree(void)
{
	this->pSolution = NULL;
	this->BeforeExpand.Add(this, &SolutionTree::OnExpanding);
}

SolutionTree::~SolutionTree(void)
{
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		delete this->Items[uItem];
	}
}

bool SolutionTree::OnKeyDown(const KEYPRESS *pKey)
{
	if(!(pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT | KEYMOD_SHIFT)) && (pKey->uKey == KEY_F2 || pKey->uKey == KEY_DELETE))
	{
		((pKey->uKey == KEY_F2) ? this->RenameKey : this->DeleteKey).Raise(this);
		return true;
	}
	return TreeView::OnKeyDown(pKey);
}

bool SolutionTree::TakesKey(const KEYPRESS *pKey)
{
	return pKey->uKey == KEY_F2 && !(pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT | KEYMOD_SHIFT));
}

const TreeItem *SolutionTree::Selected(void)
{
	return ItemOf(this->SelectedNode());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Making the nodes.

const Image *SolutionTree::ImageOf(const String &Path)
{
	static const char * const gImages[] = { ".png", ".bmp", ".jpg", ".jpeg", ".gif", ".ico", ".svg" };
	const FILEKIND eKind = Project::KindOf(Path);
	if(FormFile::IsFormFile(Path))
	{
		return Resources::FormItem.GetImage();
	}
	if(eKind == FILEKIND_HEADER)
	{
		return Resources::CodesKind.GetImage();
	}
	if(eKind != FILEKIND_OTHER)
	{
		return Resources::CodeFileKind.GetImage();
	}
	const String Extension = Files::Extension(Path);
	for(uint uImage = 0; uImage < sizeof(gImages) / sizeof(gImages[0]); uImage++)
	{
		if(Extension.IsSameName(gImages[uImage]))
		{
			return Resources::ImageItem.GetImage();
		}
	}
	return Resources::DocumentItem.GetImage();
}

TreeNode *SolutionTree::AddItem(TreeNode *pParent, const String &Text, const Image *pImage, TREEITEMKIND eKind, const String &Path, int iProject)
{
	TreeItem *pItem = new TreeItem(eKind, Path, iProject);
	this->Items.Add(pItem);
	TreeNode *pNode = pParent ? pParent->Add(Text.Text(), pItem) : this->Add(Text.Text(), pItem);
	pNode->SetImage(pImage);
	return pNode;
}

bool SolutionTree::IsWanted(const String &Name) const
{
	const uint uFilter = this->Filter.Length();
	for(const char *sName = Name.Text(); strlen(sName) >= uFilter; sName++)
	{
		if(strnicmp(sName, this->Filter.Text(), uFilter) == 0)
		{
			return true;
		}
	}
	return false;
}

void SolutionTree::AddFile(TreeNode *pParent, const Project &From, uint uProject, const String &Relative, bool bLink)
{
	const String Path = From.FullPath(Relative);
	TreeNode *pFile = this->AddItem(pParent, Files::Name(Relative), ImageOf(Relative), bLink ? ITEM_LINK : ITEM_FILE, Path, uProject);
	pFile->SetDim(From.IsExcluded(Relative));
	const List<String> Made = Project::MadeFrom(Relative);
	for(uint uMade = 0; uMade < Made.Count(); uMade++)
	{
		(void)this->AddItem(pFile, Files::Name(Made[uMade]), ImageOf(Made[uMade]), ITEM_MADE, From.FullPath(Made[uMade]), uProject);
	}
}

typedef struct _tag_Directory_Node {
	String Path;
	TreeNode *pNode;
} DIRECTORYNODE;

//The project itself for "".
static TreeNode *NodeOf(const List<DIRECTORYNODE> &Nodes, const String &Directory)
{
	for(uint uNode = Nodes.Count(); uNode > 0; uNode--)
	{
		if(Nodes[uNode - 1].Path.IsSameName(Directory.Text()))
		{
			return Nodes[uNode - 1].pNode;
		}
	}
	return Nodes[0].pNode;
}

static String DirectoryIn(const String &Relative)
{
	const int iEnd = LastIndexOf(Relative.Text(), '\\');
	return (iEnd > 0) ? Relative.Start(iEnd) : String();
}

void SolutionTree::AddFiles(TreeNode *pProject, uint uProject)
{
	const Project &From = *this->pSolution->At(uProject);
	List<DIRECTORYNODE> Nodes;
	DIRECTORYNODE Root;
	Root.pNode = pProject;
	Nodes.Add(Root);
	const List<String> &Sources = From.Files();
	StringSet Wanted(true);		//With a filter, the directories of the files that are displayed.
	const bool bAll = !this->IsFiltered() || this->IsWanted(From.Name);
	for(uint uFile = 0; uFile < Sources.Count() && !bAll; uFile++)
	{
		if(this->IsWanted(Files::Name(Sources[uFile])))
		{
			for(String Directory = DirectoryIn(Sources[uFile]); !Directory.IsEmpty(); Directory = DirectoryIn(Directory))
			{
				(void)Wanted.Add(Directory.Text());
			}
		}
	}
	const List<String> &Directories = From.Directories();
	for(uint uDirectory = 0; uDirectory < Directories.Count(); uDirectory++)
	{
		const String &Path = Directories[uDirectory];
		if(bAll || Wanted.Has(Path.Text()))
		{
			DIRECTORYNODE New;
			New.Path = Path;
			New.pNode = this->AddItem(NodeOf(Nodes, DirectoryIn(Path)), Files::Name(Path), Resources::FolderKind.GetImage(), ITEM_DIRECTORY,
				From.FullPath(Path), uProject);
			New.pNode->SetDim(From.IsExcluded(Path));
			Nodes.Add(New);
		}
	}
	const uint uOwn = Sources.Count() - From.Links.Count();		//Those come last.
	for(uint uFile = 0; uFile < Sources.Count(); uFile++)
	{
		const String &Path = Sources[uFile];
		const String Full = From.FullPath(Path);
		if((!bAll && !this->IsWanted(Files::Name(Path))) || From.IsMade(Path) || Full.IsSameName(From.Path.Text()))
		{
			continue;
		}
		if(this->pSolution->IsSaved() && Full.IsSameName(this->pSolution->Path.Text()))
		{
			continue;
		}
		this->AddFile((uFile < uOwn) ? NodeOf(Nodes, DirectoryIn(Path)) : pProject, From, uProject, Path, uFile >= uOwn);
	}
	if(this->IsFiltered() && !bAll)
	{
		for(uint uNode = 0; uNode < Nodes.Count(); uNode++)
		{
			Nodes[uNode].pNode->Expand();
		}
	}
}

void SolutionTree::AddProject(TreeNode *pParent, uint uProject)
{
	const Project &From = *this->pSolution->At(uProject);
	const bool bThere = this->pSolution->IsAvailable(uProject);
	if(this->IsFiltered() && !this->IsWanted(From.Name))
	{
		bool bAny = false;
		for(uint uFile = 0; uFile < From.Files().Count() && !bAny; uFile++)
		{
			bAny = this->IsWanted(Files::Name(From.Files()[uFile])) && !From.IsMade(From.Files()[uFile]);
		}
		if(!bAny)
		{
			return;
		}
	}
	TreeNode *pProject = this->AddItem(pParent, bThere ? From.Name : From.Name + " (unavailable)",
		From.IsLibrary() ? Resources::LibraryItem.GetImage() : Resources::ProjectItem.GetImage(), ITEM_PROJECT, From.Path, uProject);
	pProject->SetBold(uProject == this->pSolution->StartupIndex());
	pProject->SetDim(!bThere);
	if(bThere && this->IsFiltered())
	{
		this->AddFiles(pProject, uProject);
	}
	else{
		pProject->SetHasChildren(bThere && (From.Files().Count() || From.Directories().Count()));
	}
}

//What is next to the .vdsln file, like a Build.bat for all of its projects. Not when that is the directory of a project, which has it already.
void SolutionTree::AddSolutionFiles(TreeNode *pRoot)
{
	const String Directory = this->pSolution->Directory();
	if(!this->pSolution->IsSaved() || !Files::DirectoryExists(Directory))
	{
		return;
	}
	for(uint uProject = 0; uProject < this->pSolution->Count(); uProject++)
	{
		if(this->pSolution->At(uProject)->Directory().IsSameName(Directory.Text()))
		{
			return;
		}
	}
	const List<String> Paths = Files::InDirectory(Directory);
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		const String Name = Files::Name(Paths[uPath]);
		if(!Solution::IsSolutionFile(Name) && !Project::Matches(Name, Project::UsuallyIgnored(), false)
			&& !Project::Matches(Name, this->pSolution->Ignored, false) && this->IsWanted(Name))
		{
			(void)this->AddItem(pRoot, Name, ImageOf(Name), ITEM_SOLUTIONFILE, Paths[uPath], -1);
		}
	}
}

//Closes what is in a node, the deepest first.
static void CollapseBelow(TreeNode *pNode)
{
	for(TreeNode *pChild = pNode->FirstChild(); pChild; pChild = pChild->Next())
	{
		CollapseBelow(pChild);
		pChild->Collapse();
	}
}

void SolutionTree::CollapseAll(void)
{
	for(TreeNode *pTop = this->FirstNode(); pTop; pTop = pTop->Next())
	{
		CollapseBelow(pTop);
	}
}

void SolutionTree::Fill(void)
{
	const bool bFirst = !this->FirstNode() && !this->OpenBefore.Count();
	const List<String> Open = this->FirstNode() ? this->OpenPaths() : this->OpenBefore;
	const TreeItem *pSelected = this->Selected();
	const String Before = pSelected ? pSelected->Path : String();
	const int iTop = this->TopRow();

	this->Clear();
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		delete this->Items[uItem];
	}
	this->Items.Clear();
	if(!this->pSolution || !this->pSolution->IsOpen())
	{
		this->OpenBefore.Clear();
		return;
	}
	uint uThere = 0;
	const uint uCount = this->pSolution->Count();
	for(uint uProject = 0; uProject < uCount; uProject++)
	{
		uThere += this->pSolution->IsAvailable(uProject) ? 1 : 0;
	}
	char sCount[64];
	if(uThere == uCount)
	{
		snprintf(sCount, sizeof(sCount), " (%u project%s)", uCount, (uCount == 1) ? "" : "s");
	}
	else{
		snprintf(sCount, sizeof(sCount), " (%u of %u projects)", uThere, uCount);
	}
	TreeNode *pRoot = this->AddItem(NULL, String("Solution '") + this->pSolution->Name() + "'" + sCount, Resources::SolutionItem.GetImage(), ITEM_SOLUTION,
		this->pSolution->IsSaved() ? this->pSolution->Path : String(), -1);
	for(uint uProject = 0; uProject < uCount; uProject++)
	{
		this->AddProject(pRoot, uProject);
	}
	this->AddSolutionFiles(pRoot);
	pRoot->Expand();
	if(!this->IsFiltered())
	{
		if(bFirst && uCount == 1)
		{
			pRoot->FirstChild()->Expand();
		}
		this->SetOpenPaths(Open);
	}
	if(!Before.IsEmpty())
	{
		(void)this->SelectPath(Before);
	}
	this->SetTopRow(iTop);
}

void SolutionTree::SetFilter(const char *sFilter)
{
	if(!this->IsFiltered())
	{
		this->OpenBefore = this->OpenPaths(); //Everything that is found is open.
	}
	this->Filter = sFilter;
	this->Clear();
	this->Fill();
}

void SolutionTree::OnExpanding(Component *pSender)
{
	TreeNode *pNode = this->ExpandingNode();
	const TreeItem *pItem = ItemOf(pNode);
	if(pItem && pItem->eKind == ITEM_PROJECT && !pNode->FirstChild())
	{
		pNode->SetHasChildren(false);
		this->AddFiles(pNode, pItem->iProject);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Finding and opening.

void SolutionTree::ReadOpen(TreeNode *pFirst, StringSet *pOut)
{
	for(TreeNode *pNode = pFirst; pNode; pNode = pNode->Next())
	{
		if(pNode->Expanded() && pNode->HasChildren())
		{
			(void)pOut->Add(ItemOf(pNode)->Path.Text());
			this->ReadOpen(pNode->FirstChild(), pOut);
		}
	}
}

void SolutionTree::OpenAgain(TreeNode *pFirst, const StringSet &Open)
{
	for(TreeNode *pNode = pFirst; pNode; pNode = pNode->Next())
	{
		if(Open.Has(ItemOf(pNode)->Path.Text()))
		{
			pNode->Expand();
			this->OpenAgain(pNode->FirstChild(), Open);
		}
	}
}

TreeNode *SolutionTree::FindPath(const String &Path)
{
	TreeNode *pRoot = this->FirstNode();
	for(TreeNode *pNode = pRoot ? pRoot->FirstChild() : NULL; pNode; )
	{
		const TreeItem *pItem = ItemOf(pNode);
		if(pItem->Path.IsSameName(Path.Text()))
		{
			return pNode;
		}
		const String Start = ((pItem->eKind == ITEM_PROJECT) ? Files::Directory(pItem->Path) : pItem->Path) + "\\";
		bool bIn = pItem->eKind != ITEM_FILE && Path.Length() > Start.Length() && strnicmp(Path.Text(), Start.Text(), Start.Length()) == 0;
		if(pItem->eKind == ITEM_PROJECT)
		{
			bIn = this->pSolution->ProjectOf(Path) == this->pSolution->At(pItem->iProject);
			if(bIn && !pNode->FirstChild() && pNode->HasChildren())
			{
				pNode->Expand(); //Now it has them.
			}
		}
		else if(pItem->eKind == ITEM_FILE && pNode->FirstChild())
		{
			for(TreeNode *pMade = pNode->FirstChild(); pMade; pMade = pMade->Next())
			{
				if(ItemOf(pMade)->Path.IsSameName(Path.Text()))
				{
					return pMade;
				}
			}
		}
		pNode = bIn ? pNode->FirstChild() : pNode->Next();
	}
	return NULL;
}

bool SolutionTree::SelectPath(const String &Path)
{
	TreeNode *pRoot = this->FirstNode();
	TreeNode *pNode = (pRoot && ItemOf(pRoot)->Path.IsSameName(Path.Text())) ? pRoot : this->FindPath(Path);
	if(pNode)
	{
		this->SetSelectedNode(pNode);
		this->EnsureVisible(pNode);
	}
	return pNode != NULL;
}

static TreeNode *After(TreeNode *pNode)
{
	if(pNode->FirstChild())
	{
		return pNode->FirstChild();
	}
	while(pNode && !pNode->Next())
	{
		pNode = pNode->Parent();
	}
	return pNode ? pNode->Next() : NULL;
}

bool SolutionTree::SelectFirstMatch(void)
{
	for(TreeNode *pNode = this->IsFiltered() ? this->FirstNode() : NULL; pNode; pNode = After(pNode))
	{
		const TreeItem *pItem = ItemOf(pNode);
		if(pItem->eKind != ITEM_SOLUTION && pItem->eKind != ITEM_DIRECTORY && this->IsWanted(pNode->Text()))
		{
			this->SetSelectedNode(pNode);
			this->EnsureVisible(pNode);
			return true;
		}
	}
	return false;
}

bool SolutionTree::SelectNext(void)
{
	TreeNode *pSelected = this->SelectedNode();
	if(!pSelected || !pSelected->Parent())
	{
		return false;
	}
	TreeNode *pOther = pSelected->Next();
	for(TreeNode *pBefore = pSelected->Parent()->FirstChild(); !pOther && pBefore != pSelected; pBefore = pBefore->Next())
	{
		pOther = (pBefore->Next() == pSelected) ? pBefore : NULL;
	}
	this->SetSelectedNode(pOther ? pOther : pSelected->Parent());
	return true;
}

List<String> SolutionTree::OpenPaths(void)
{
	if(this->IsFiltered())
	{
		return this->OpenBefore;
	}
	StringSet Open(true);
	this->ReadOpen(this->FirstNode(), &Open);
	List<String> Out;
	for(uint uPath = 0; uPath < Open.Count(); uPath++)
	{
		Out.Add(Open.Text(uPath));
	}
	return Out;
}

void SolutionTree::SetOpenPaths(const List<String> &Paths)
{
	StringSet Open(true);
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		(void)Open.Add(Paths[uPath].Text());
	}
	this->OpenAgain(this->FirstNode(), Open);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
