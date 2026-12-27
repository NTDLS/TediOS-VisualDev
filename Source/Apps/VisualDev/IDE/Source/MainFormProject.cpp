////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORMPROJECT_CPP_
#define _VISUALDEV_MAINFORMPROJECT_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: the project, and the pane with its files.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "FileTools.h"
#include "Common/FormFiles/CodeFile.h"
#include "Common/Trash/Trash.h"

#include "MainForm.h"
#include "NewProjectForm.h"
#include "ResourcesForm.h"
#include "SettingsForm.h"
#include "TOSVersion.H"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_RECENT		10
#define DEFAULT_PLACE	"Projects"	//The directory for new ones, on the disk of the current directory.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The projects that were open before: a path in each line of Recent.txt, next to the application, the last one first.

static List<String> LinesOf(const String &Text)
{
	List<String> Out;
	String Line;
	for(const char *sText = Text.Text(); ; sText++)
	{
		if(*sText == '\n' || !*sText)
		{
			if(!Line.IsEmpty())
			{
				Out.Add(Line);
			}
			Line = String();
			if(!*sText)
			{
				return Out;
			}
		}
		else if(*sText != '\r')
		{
			Line += *sText;
		}
	}
}

void MainForm::ReadRecent(void)
{
	char sPath[APPLICATION_MAX_PATH];
	String Text;
	String Why;
	AppSettings::GetPath(TOS_APP_ID, "Recent.txt", sPath);
	if(FileTools::ReadText(sPath, &Text, &Why))
	{
		this->Recent = LinesOf(Text);
	}
}

void MainForm::AddRecent(const String &Path)
{
	List<String> New;
	New.Add(Path);
	for(uint uRecent = 0; uRecent < this->Recent.Count() && New.Count() < MAX_RECENT; uRecent++)
	{
		if(!this->Recent[uRecent].IsSameName(Path.Text()))
		{
			New.Add(this->Recent[uRecent]);
		}
	}
	this->Recent = New;
	String Text;
	for(uint uRecent = 0; uRecent < New.Count(); uRecent++)
	{
		Text += New[uRecent] + "\r\n";
	}
	char sPath[APPLICATION_MAX_PATH];
	String Why;
	AppSettings::GetPath(TOS_APP_ID, "Recent.txt", sPath);
	(void)FileTools::WriteText(sPath, Text, &Why); //On a CD it is not possible.
}

void MainForm::OnRecentMenu(Component *pSender)
{
	this->RecentProjectsItem->SubMenu()->Clear();
	for(uint uRecent = 0; uRecent < this->Recent.Count(); uRecent++)
	{
		this->RecentProjectsItem->SubMenu()->Add(this->Recent[uRecent].Text(), this, &MainForm::OnRecent)->SetTag((void *)(size_t)uRecent);
	}
}

void MainForm::OnRecent(Component *pSender)
{
	const uint uRecent = (uint)(size_t)((MenuItem *)pSender)->Tag();
	if(uRecent < this->Recent.Count())
	{
		const String Path = this->Recent[uRecent]; //A copy: opening it changes the list.
		(void)this->OpenProject(Path);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The tabs that were open, with the objects: a line for each, "12 Source\Main.cpp". The current one starts with a "*".

String MainForm::TabsPath(void)
{
	return this->Work.FullPath(this->Work.Intermediate) + "\\" + this->Work.Name + ".tabs";
}

void MainForm::SaveTabs(void)
{
	String Text;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		if(!pDocument->Path().IsEmpty())
		{
			char sLine[24];
			snprintf(sLine, sizeof(sLine), "%s%d ", (pDocument == this->Current()) ? "*" : "", pDocument->Editor.CursorLine() + 1);
			Text += String(sLine) + this->Work.RelativePath(pDocument->Path()) + "\r\n";
		}
	}
	for(uint uBreakpoint = 0; uBreakpoint < this->Target.BreakpointCount(); uBreakpoint++)
	{
		const BREAKPOINT &Breakpoint = this->Target.BreakpointAt(uBreakpoint);
		char sLine[24];
		snprintf(sLine, sizeof(sLine), "!%u ", Breakpoint.uLine);
		Text += String(sLine) + this->Work.RelativePath(Breakpoint.Path) + "\r\n";
	}
	for(uint uWatch = 0; uWatch < this->Values.Watches().Count(); uWatch++)
	{
		Text += String("? ") + this->Values.Watches()[uWatch] + "\r\n";
	}
	String Why;
	(void)(FileTools::MakeDirectory(Files::Directory(this->TabsPath()), &Why) && FileTools::WriteText(this->TabsPath(), Text, &Why));
}

void MainForm::LoadTabs(void)
{
	String Text;
	String Why;
	if(!FileTools::ReadText(this->TabsPath(), &Text, &Why))
	{
		//A new project: its first form, or else its first file.
		String First;
		bool bForm = false;
		for(uint uFolder = 0; uFolder < this->Work.Folders.Count(); uFolder++)
		{
			for(uint uFile = 0; uFile < this->Work.Folders[uFolder].Files.Count() && !bForm; uFile++)
			{
				const String &File = this->Work.Folders[uFolder].Files[uFile];
				bForm = FormFile::IsFormFile(File);
				First = (bForm || First.IsEmpty()) ? File : First;
			}
		}
		if(!First.IsEmpty())
		{
			(void)this->OpenDocument(this->Work.FullPath(First), true);
		}
		return;
	}
	const List<String> Lines = LinesOf(Text);
	//First the breakpoints and watches: a file that is opened displays its breakpoints.
	List<String> Watches;
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		const char *sLine = Lines[uLine].Text();
		const int iSpace = IndexOf(sLine, ' ');
		if(sLine[0] == '?' && iSpace == 1)
		{
			Watches.Add(String(sLine + 2));
		}
		else if(sLine[0] == '!' && iSpace > 0)
		{
			this->Target.ToggleBreakpoint(this->Work.FullPath(sLine + iSpace + 1).Text(), atoi(sLine + 1));
		}
	}
	this->Values.SetWatches(Watches);
	Document *pCurrent = NULL;
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		const char *sLine = Lines[uLine].Text();
		if(sLine[0] == '!' || sLine[0] == '?')
		{
			continue;
		}
		const bool bCurrent = sLine[0] == '*';
		sLine += bCurrent ? 1 : 0;
		const int iSpace = IndexOf(sLine, ' ');
		Document *pDocument = (iSpace > 0) ? this->OpenDocument(this->Work.FullPath(sLine + iSpace + 1), true) : NULL;
		if(pDocument)
		{
			pDocument->Editor.GoToLine(atoi(sLine) - 1);
			pCurrent = bCurrent ? pDocument : pCurrent;
		}
	}
	if(pCurrent)
	{
		(void)this->OpenDocument(pCurrent->Path());
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool MainForm::OpenProject(const String &Path)
{
	Project New;
	String Why;
	if(!New.Load(Path.Text(), &Why))
	{
		this->ShowError(Why);
		return false;
	}
	if(!this->CloseProject())
	{
		return false;
	}
	this->Work = New;
	this->iErrorLine = -1;
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		this->Output.ClearText((OUTPUTTAB)iTab);
	}
	(void)SetCurrentDirectory(this->Work.Directory().Text()); //What it runs starts there, and the dialogs too.
	this->Pane.Fill(&this->Work);
	this->AddRecent(this->Work.Path);
	this->MakeAllCode();
	this->LoadTabs();
	this->UpdateState();
	return true;
}

bool MainForm::CloseProject(void)
{
	if(!this->Work.IsOpen())
	{
		return this->CloseAll();
	}
	if(this->pBuild)
	{
		this->OnStopBuild(this);
	}
	if(!this->StopApplication(true))
	{
		return false;
	}
	//Before the tabs close: those of files that have no name yet get one here.
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument]->IsModified())
		{
			const uint uCurrent = (uint)this->Tabs.SelectedIndex();
			this->Tabs.SetSelectedIndex(uDocument);
			if(!this->AskToSave(this->Documents[uDocument]))
			{
				return false;
			}
			this->Documents[uDocument]->Editor.SetSaved(); //Saved, or the changes do not matter: it does not ask again.
			this->Tabs.SetSelectedIndex(uCurrent);
		}
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->ReadBreakpoints(this->Documents[uDocument]);
	}
	this->SaveTabs();
	(void)this->CloseAll();
	this->Work.Clear();
	this->Completion.Restart();
	this->Target.RemoveBreakpoints();
	this->Values.SetWatches(List<String>());
	this->Pane.Fill(&this->Work);
	this->UpdateState();
	return true;
}

bool MainForm::SaveProject(void)
{
	String Why;
	const bool bOK = this->Work.Save(&Why);
	if(!bOK)
	{
		this->ShowError(Why);
	}
	this->Pane.Fill(&this->Work);
	this->UpdateState();
	return bOK;
}

void MainForm::OnNewProject(Component *pSender)
{
	//Next to the last one.
	String Location;
	if(this->Recent.Count())
	{
		Location = Files::Directory(Files::Directory(this->Recent[0]));
	}
	else{
		char sPath[APPLICATION_MAX_PATH];
		Location = FullPath("\\" DEFAULT_PLACE, sPath) ? sPath : "C:\\" DEFAULT_PLACE;
	}
	NewProjectForm Form(Location.Text());
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		(void)this->OpenProject(Form.Created());
	}
}

void MainForm::OnOpenProject(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetExtension(PROJECT_EXTENSION);
	if(this->Recent.Count())
	{
		Dialog.SetDirectory(Files::Directory(Files::Directory(this->Recent[0])).Text());
	}
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		(void)this->OpenProject(Dialog.FileName());
	}
}

void MainForm::OnCloseProject(Component *pSender)
{
	(void)this->CloseProject();
}

//The project has the new settings when OK was clicked. The next build sees what they change.
void MainForm::OnSettings(Component *pSender)
{
	if(this->Work.IsOpen())
	{
		SettingsForm Form(&this->Work);
		if(Form.ShowDialog(this) == DIALOG_OK)
		{
			(void)this->SaveProject();
			this->Completion.Restart(); //Another define can change everything.
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The resources.

//A project without them gets the file when OK is clicked: next to its sources, so that they find Resources.h.
void MainForm::OnResources(Component *pSender)
{
	if(!this->Work.IsOpen())
	{
		return;
	}
	String Path = this->Work.ResourcesPath();
	if(Path.IsEmpty())
	{
		const String Source = this->Work.Directory() + "\\Source";
		Path = (Files::DirectoryExists(Source) ? Source : this->Work.Directory()) + "\\" RESOURCES_FILE;
	}
	this->EditResources(Path);
}

void MainForm::EditResources(const String &Path)
{
	//What was typed in its tab counts too.
	const int iTab = this->IndexOfPath(Path);
	if(iTab >= 0 && this->Documents[iTab]->IsModified() && !this->SaveDocument(this->Documents[iTab], false))
	{
		return;
	}
	ResourceFile Resources;
	String Why;
	uint uLine = 0;
	Resources.Start(Path);
	if(Files::Exists(Path) && !Resources.Load(Path, &Why, &uLine))
	{
		Document *pDocument = this->OpenDocument(Path);
		if(pDocument && uLine)
		{
			pDocument->Editor.GoToLine(uLine - 1);
		}
		this->ShowError(Why);
		return;
	}
	ResourcesForm Form(&Resources);
	if(Form.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	if(!Resources.Save(&Why))
	{
		this->ShowError(Why);
		return;
	}
	if(iTab >= 0 && !this->Documents[iTab]->Load(Path.Text(), &Why))
	{
		this->ShowError(Why);
	}
	if(!this->Work.FindFile(this->Work.RelativePath(Path)))
	{
		this->Work.AddFile(this->Work.RelativePath(Path));
		(void)this->SaveProject();
	}
	this->MakeResources(Resources);
	this->UpdateState();
}

//Now, and not only when it is built: then the names are completed.
void MainForm::MakeResources(const ResourceFile &Resources)
{
	String Before;
	String After;
	String Why;
	uint uLine = 0;
	(void)FileTools::ReadText(Resources.HeaderPath(), &Before, &Why);
	if(!Resources.Generate(CODEOPTIONS(), &Why, &uLine))
	{
		this->ShowError(Why);
		return;
	}
	this->CheckDisk();
	(void)FileTools::ReadText(Resources.HeaderPath(), &After, &Why);
	if(!After.Is(Before.Text()))
	{
		this->Completion.Restart();
	}
}

bool MainForm::MakeCode(const String &Path)
{
	String Before;
	String After;
	String Why;
	String Header;
	uint uLine = 0;
	bool bOK = false;
	if(ResourceFile::IsResourceFile(Path))
	{
		ResourceFile Resources;
		Resources.Start(Path);
		Header = Resources.HeaderPath();
		(void)FileTools::ReadText(Header, &Before, &Why);
		bOK = Resources.Load(Path, &Why, &uLine) && Resources.Generate(CODEOPTIONS(), &Why, &uLine);
	}
	else if(FormFile::IsFormFile(Path))
	{
		FormFile Form;
		Form.Start(Path);
		Header = Form.HeaderPath();
		(void)FileTools::ReadText(Header, &Before, &Why);
		bOK = Form.Load(Path, &Why, &uLine) && Form.Generate(this->Work.ResourcesPath(), CODEOPTIONS(), &Why, &uLine);
	}
	//A mistake is one of the next build: it can still be typed.
	return bOK && FileTools::ReadText(Header, &After, &Why) && !After.Is(Before.Text());
}

void MainForm::MakeAllCode(void)
{
	for(uint uFolder = 0; uFolder < this->Work.Folders.Count(); uFolder++)
	{
		const List<String> &Names = this->Work.Folders[uFolder].Files;
		for(uint uFile = 0; uFile < Names.Count(); uFile++)
		{
			(void)this->MakeCode(this->Work.FullPath(Names[uFile]));
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The pane.

bool MainForm::PickFolder(uint *pFolder)
{
	const PROJECTITEM eItem = this->Pane.Selected(pFolder);
	return eItem == ITEM_FOLDER || eItem == ITEM_FILE || eItem == ITEM_MADE;
}

String MainForm::SelectedPath(void)
{
	uint uFolder;
	uint uFile;
	const PROJECTITEM eItem = this->Pane.Selected(&uFolder, &uFile);
	if(eItem != ITEM_FILE && eItem != ITEM_MADE)
	{
		return String();
	}
	const String &Relative = this->Work.Folders[uFolder].Files[uFile];
	return this->Work.FullPath((eItem == ITEM_FILE) ? Relative : this->Work.MadeFrom(Relative)[this->Pane.SelectedMade()]);
}

void MainForm::OnProjectMenu(Component *pSender)
{
	const PROJECTITEM eItem = this->Pane.Selected();
	const bool bProject = this->Work.IsOpen();
	for(MenuItem *pItem = this->PaneMenu.First(); pItem; pItem = this->PaneMenu.Next(pItem))
	{
		pItem->SetEnabled(bProject);
	}
	this->OpenItemItem->SetEnabled(eItem == ITEM_FILE || eItem == ITEM_MADE);
	this->OpenAsTextItem->SetEnabled(eItem == ITEM_FILE || eItem == ITEM_MADE);
	this->RenameItem->SetEnabled(eItem == ITEM_FILE || eItem == ITEM_FOLDER);
	this->RemoveItem->SetEnabled(eItem == ITEM_FILE || eItem == ITEM_FOLDER);
	this->DeleteItem->SetEnabled(eItem == ITEM_FILE);
}

void MainForm::OnItemActivated(Component *pSender)
{
	const PROJECTITEM eItem = this->Pane.Selected();
	if(eItem == ITEM_FILE || eItem == ITEM_MADE)
	{
		this->OnOpenItem(pSender);
	}
	else if(this->Pane.SelectedNode())
	{
		this->Pane.SelectedNode()->Toggle();
	}
}

void MainForm::OnOpenItem(Component *pSender)
{
	const String Path = this->SelectedPath();
	if(!Path.IsEmpty())
	{
		if(ResourceFile::IsResourceFile(Path))
		{
			this->EditResources(Path);
		}
		else{
			(void)this->OpenDocument(Path);
		}
	}
}

void MainForm::OnOpenAsText(Component *pSender)
{
	const String Path = this->SelectedPath();
	if(!Path.IsEmpty())
	{
		Document *pDocument = this->OpenDocument(Path);
		if(pDocument && pDocument->IsDesigned())
		{
			(void)this->ShowDesign(pDocument, false);
		}
	}
}

//The text of a new header or source. sInside is for a header.
static String NewText(const String &Name, const String &Inside = String("\r\n\r\n\r\n"))
{
	const String Line(CODEFILE_LINE);
	const FILEKIND eKind = Project::KindOf(Name);
	if(eKind == FILEKIND_HEADER)
	{
		String Guard("_");
		for(const char *sName = Name.Text(); *sName; sName++)
		{
			Guard += (TextDocument::IsWordChar(*sName) && (byte)*sName < 128) ? ToUpper(*sName) : '_';
		}
		Guard += "_";
		return Line + "#ifndef " + Guard + "\r\n#define " + Guard + "\r\n" + Line + Inside + Line + "#endif\r\n";
	}
	return (eKind == FILEKIND_CPP || eKind == FILEKIND_C) ? Line + "\r\n" : String();
}

void MainForm::OnNewFile(Component *pSender)
{
	char sName[APPLICATION_MAX_PATH] = "";
	if(!this->Work.IsOpen() || !InputBox::Show(this, "New file", "Name, like Source\\Tools.cpp:", sName, sizeof(sName)) || !sName[0])
	{
		return;
	}
	const String Path = this->Work.FullPath(sName);
	SYSFILEINFO Info;
	if(Path.IsEmpty() || FileSystem::GetFileInfo(Path.Text(), &Info))
	{
		this->ShowError(Path + (Path.IsEmpty() ? "The name is too long." : " exists already. Use \"Add file\" for it."));
		return;
	}
	String Why;
	if(!FileTools::MakeDirectory(Files::Directory(Path), &Why) || !FileTools::WriteText(Path, NewText(Files::Name(Path)), &Why))
	{
		this->ShowError(Why);
		return;
	}
	uint uFolder;
	const bool bFolder = this->PickFolder(&uFolder);
	this->Work.AddFile(this->Work.RelativePath(Path), bFolder ? this->Work.Folders[uFolder].Name.Text() : NULL);
	(void)this->SaveProject();
	(void)this->OpenDocument(Path);
}

//The three files of a form: what is on it, and the class of the application with its code.
void MainForm::OnNewForm(Component *pSender)
{
	char sName[APPLICATION_MAX_PATH] = "";
	if(!this->Work.IsOpen() || !InputBox::Show(this, "New form", "Name of the class, like SettingsForm:", sName, sizeof(sName)) || !sName[0])
	{
		return;
	}
	if(!CodeFile::IsName(sName) || ControlTypes::IsReserved(sName) || ControlTypes::Find(sName))
	{
		this->ShowError(String("\"") + sName + "\" can not be the name of a form. Use letters, digits and _, like SettingsForm.");
		return;
	}
	const String Source = this->Work.Directory() + "\\Source";
	const String Base = (Files::DirectoryExists(Source) ? Source : this->Work.Directory()) + "\\" + sName;
	static const char * const gExtensions[] = { FORM_EXTENSION, ".h", ".cpp" };
	for(uint uExtension = 0; uExtension < 3; uExtension++)
	{
		if(Files::Exists(Base + gExtensions[uExtension]))
		{
			this->ShowError(Base + gExtensions[uExtension] + " exists already.");
			return;
		}
	}
	const String Class(sName);
	const String Inside = String("\r\n#include \"") + Class + FORM_DESIGN ".h\"\r\n\r\n" CODEFILE_LINE "\r\nclass " + Class + " : public " + Class + FORM_DESIGN
		+ " {\r\npublic:\r\n\t" + Class + "(void);\r\n};\r\n\r\n";
	const String Body = NewText(Class + ".cpp") + "#include \"" + Class + ".h\"\r\n\r\n" CODEFILE_LINE "\r\n" + Class + "::" + Class
		+ "(void)\r\n{\r\n}\r\n\r\n" CODEFILE_LINE;
	FormFile Form;
	String Why;
	Form.Start(Base + FORM_EXTENSION);
	Form.Form.Set("Text", Class);
	Form.Form.Set("ClientSize", "400, 240");
	if(!Form.Save(&Why) || !FileTools::WriteText(Base + ".h", NewText(Class + ".h", Inside), &Why)
		|| !FileTools::WriteText(Base + ".cpp", Body, &Why))
	{
		this->ShowError(Why);
		return;
	}
	this->Work.AddFile(this->Work.RelativePath(Base + FORM_EXTENSION), FOLDER_SOURCES);
	this->Work.AddFile(this->Work.RelativePath(Base + ".cpp"));
	this->Work.AddFile(this->Work.RelativePath(Base + ".h"));
	(void)this->MakeCode(Form.Path);
	(void)this->SaveProject();
	this->Completion.Restart();
	(void)this->OpenDocument(Form.Path);
}

void MainForm::OnAddFile(Component *pSender)
{
	if(!this->Work.IsOpen())
	{
		return;
	}
	OpenFileDialog Dialog;
	Dialog.SetDirectory(this->Work.Directory().Text());
	if(Dialog.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	const String Relative = this->Work.RelativePath(Dialog.FileName());
	if(this->Work.FindFile(Relative))
	{
		this->ShowError(Relative + " is in the project already.");
		return;
	}
	uint uFolder;
	const bool bFolder = this->PickFolder(&uFolder);
	this->Work.AddFile(Relative, bFolder ? this->Work.Folders[uFolder].Name.Text() : NULL);
	(void)this->SaveProject();
}

void MainForm::OnNewFolder(Component *pSender)
{
	char sName[64] = "";
	if(this->Work.IsOpen() && InputBox::Show(this, "New folder", "Name of the folder in the project:", sName, sizeof(sName)) && sName[0])
	{
		(void)this->Work.FindFolder(sName, true);
		(void)this->SaveProject();
	}
}

//A file also on the disk.
void MainForm::OnRenameItem(Component *pSender)
{
	uint uFolder;
	uint uFile;
	const PROJECTITEM eItem = this->Pane.Selected(&uFolder, &uFile);
	if(eItem != ITEM_FILE && eItem != ITEM_FOLDER)
	{
		return;
	}
	ProjectFolder *pFolder = &this->Work.Folders[uFolder];
	const String Old = (eItem == ITEM_FOLDER) ? pFolder->Name : Files::Name(pFolder->Files[uFile]);
	char sName[FILE_MAX_NAME];
	snprintf(sName, sizeof(sName), "%s", Old.Text());
	if(!InputBox::Show(this, "Rename", "New name:", sName, sizeof(sName)) || !sName[0] || Old.Is(sName))
	{
		return;
	}
	if(eItem == ITEM_FOLDER)
	{
		if(!Old.IsSameName(sName) && this->Work.FindFolder(sName, false))
		{
			this->ShowError(String(sName) + " exists already.");
			return;
		}
		pFolder->Name = sName;
		(void)this->SaveProject();
		this->Pane.SelectFolder(uFolder);
		return;
	}

	const String From = this->Work.FullPath(pFolder->Files[uFile]);
	const String To = Files::Directory(From) + "\\" + sName;
	SYSFILEINFO Info;
	if(IndexOf(sName, '\\') >= 0 || IndexOf(sName, '/') >= 0 || (!Old.IsSameName(sName) && FileSystem::GetFileInfo(To.Text(), &Info)))
	{
		this->ShowError(To + " is not possible: it exists already, or it is in another directory.");
		return;
	}
	if(!FileSystem::Rename(From.Text(), To.Text()))
	{
		this->ShowError(From + " could not be renamed: " + FileSystem::LastErrorText() + ".");
		return;
	}
	//Its tab stays as it is, with what was not saved.
	const int iTab = this->IndexOfPath(From);
	if(iTab >= 0)
	{
		this->ReadBreakpoints(this->Documents[iTab]);
		this->Documents[iTab]->SetPath(To);
		this->ShowTabText(iTab);
	}
	this->MoveBreakpoints(From, To);
	pFolder->Files[uFile] = this->Work.RelativePath(To);
	(void)this->MakeCode(To);
	(void)this->SaveProject();
	this->Pane.SelectFile(uFolder, uFile);
}

//Only from the project: the files stay on the disk.
void MainForm::OnRemoveItem(Component *pSender)
{
	uint uFolder;
	uint uFile;
	const PROJECTITEM eItem = this->Pane.Selected(&uFolder, &uFile);
	if(eItem == ITEM_FOLDER)
	{
		if(this->Work.Folders[uFolder].Files.Count() && MessageBox::Show(this, (String("Remove ") + this->Work.Folders[uFolder].Name
			+ " and its files from the project?\n\nThe files stay on the disk.").Text(), TOS_APP_NAME, MB_YESNO, ICON_QUESTION) != DIALOG_YES)
		{
			return;
		}
	}
	else if(eItem != ITEM_FILE)
	{
		return;
	}
	this->RemoveFromProject(eItem, uFolder, uFile);
}

//To the Trash Bin, and from the project. Without the Trash Bin it asks first.
void MainForm::OnDeleteItem(Component *pSender)
{
	uint uFolder;
	uint uFile;
	if(this->Pane.Selected(&uFolder, &uFile) != ITEM_FILE)
	{
		return;
	}
	const String Path = this->Work.FullPath(this->Work.Folders[uFolder].Files[uFile]);
	const String Name = Files::Name(Path);
	int iTab = this->IndexOfPath(Path);
	const bool bTrash = TrashBin::CanPut(Path.Text());
	String Question;
	if(iTab >= 0 && this->Documents[iTab]->IsModified())
	{
		Question = Name + " has changes that are not saved. ";
	}
	Question += bTrash ? "" : "This can not go to the Trash Bin. ";
	if(!Question.IsEmpty() && MessageBox::Show(this, (Question + "Delete it" + (bTrash ? "?" : " for good?")).Text(), TOS_APP_NAME, MB_YESNO,
		ICON_WARNING) != DIALOG_YES)
	{
		return;
	}
	FILEOPERATION Operation;
	memset(&Operation, 0, sizeof(Operation));
	const bool bDeleted = bTrash ? TrashBin::Put(Path.Text(), &Operation) : FileSystem::DeleteTree(Path.Text(), &Operation);
	if(!bDeleted && Operation.uError != SFSERROR_NOT_FOUND && Operation.uError != SFSERROR_PATH_NOT_FOUND)
	{
		MessageBox::Show(this, (String(Operation.sFailed) + " " + Operation.sPath + ":\n" + FileSystem::ErrorText(Operation.uError) + ".").Text(),
			TOS_APP_NAME, MB_OK, ICON_ERROR);
		return;
	}
	iTab = this->IndexOfPath(Path);
	if(iTab >= 0)
	{
		this->RemoveDocument(iTab);
	}
	this->Target.SetBreakpoints(Path.Text(), List<uint>());
	this->RemoveFromProject(ITEM_FILE, uFolder, uFile);
	this->Status.SetText((Name + ((bDeleted && bTrash) ? " is in the Trash Bin now." : " was deleted.")).Text());
}

void MainForm::RemoveFromProject(PROJECTITEM eItem, uint uFolder, uint uFile)
{
	uint uNext = 0;
	const bool bNext = this->Pane.FileNextTo(&uNext);
	if(eItem == ITEM_FILE)
	{
		this->Work.RemoveFile(uFolder, uFile);
	}
	else{
		this->Work.RemoveFolder(uFolder);
	}
	(void)this->SaveProject();
	//What was next to it, so that Del can go on.
	if(bNext)
	{
		this->Pane.SelectFile(uFolder, (uNext > uFile) ? uNext - 1 : uNext);
	}
	else if(this->Work.Folders.Count())
	{
		this->Pane.SelectFolder((uFolder < this->Work.Folders.Count()) ? uFolder : this->Work.Folders.Count() - 1);
	}
}

//A file can be dragged to another folder.
void MainForm::OnDragItem(Component *pSender)
{
	if(this->Pane.Selected() == ITEM_FILE)
	{
		this->DoDragDrop(&this->Pane);
	}
}

void MainForm::OnItemOver(Component *pSender)
{
	uint uTo;
	uint uFrom;
	const bool bPossible = this->Pane.DropFolder(&uTo) && this->Pane.Selected(&uFrom) == ITEM_FILE && uTo != uFrom;
	this->SetDragEffect(bPossible ? DRAG_MOVE : DRAG_NONE);
}

void MainForm::OnDrop(Component *pSender)
{
	uint uTo;
	uint uFrom;
	uint uFile;
	if(this->Pane.DropFolder(&uTo) && this->Pane.Selected(&uFrom, &uFile) == ITEM_FILE && uTo != uFrom)
	{
		const String File = this->Work.Folders[uFrom].Files[uFile];
		this->Work.RemoveFile(uFrom, uFile);
		this->Work.Folders[uTo].Files.Add(File);
		(void)this->SaveProject();
		this->Pane.SelectFile(uTo, this->Work.Folders[uTo].Files.Count() - 1);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
