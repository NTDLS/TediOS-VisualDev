////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORMPROJECT_CPP_
#define _VISUALDEV_MAINFORMPROJECT_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: the solution with its projects, and the tree with their files.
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
#include "Resources.h"
#include "AppId.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_RECENT		10
#define EXPLORE			APPS_DIRECTORY "\\Explore\\Explore" APPLICATION_EXTENSION
#define DEFAULT_PLACE	"Projects"	//The directory for new ones, on the disk of the current directory.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The solutions and projects that were open before: a path in each line of Recent.txt, next to the application, the last one first.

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
		(void)this->OpenSolution(Path);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//What is remembered for the user, next to the solution: Tools.vduser. A line for each thing: "tab 12 Hello\Main.cpp", the current one is "current 12 ...".

String MainForm::UserPath(void)
{
	return Files::WithoutExtension(this->Work.MainPath()) + PROJECT_USER_EXTENSION;
}

static String UserLine(const char *sWhat, int iLine, const String &Text)
{
	char sLine[48];
	snprintf(sLine, sizeof(sLine), "%s %d ", sWhat, iLine);
	return String(sLine) + Text + "\r\n";
}

void MainForm::SaveUser(void)
{
	if(!this->Work.IsOpen())
	{
		return;
	}
	String Text = String("configuration ") + this->Work.Configuration() + "\r\n";
	if(this->Work.Startup())
	{
		Text += String("startup ") + this->Work.RelativePath(this->Work.Startup()->Path) + "\r\n";
	}
	const List<String> Open = this->Pane.OpenPaths();
	for(uint uOpen = 0; uOpen < Open.Count(); uOpen++)
	{
		Text += Open[uOpen].IsEmpty() ? String() : String("open ") + this->Work.RelativePath(Open[uOpen]) + "\r\n";
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		if(!pDocument->Path().IsEmpty())
		{
			Text += UserLine((pDocument == this->Current()) ? "current" : "tab", pDocument->Editor.CursorLine() + 1, this->Work.RelativePath(pDocument->Path()));
		}
	}
	for(uint uBreakpoint = 0; uBreakpoint < this->Target.BreakpointCount(); uBreakpoint++)
	{
		const BREAKPOINT &Breakpoint = this->Target.BreakpointAt(uBreakpoint);
		Text += UserLine("breakpoint", Breakpoint.uLine, this->Work.RelativePath(Breakpoint.Path));
	}
	for(uint uWatch = 0; uWatch < this->Values.Watches().Count(); uWatch++)
	{
		Text += String("watch ") + this->Values.Watches()[uWatch] + "\r\n";
	}
	String Why;
	(void)FileTools::WriteText(this->UserPath(), Text, &Why); //On a CD it is not possible.
}

//What a line is about, and the rest of it.
static bool TakeLine(const String &Line, const char *sWhat, String *pRest)
{
	const uint uWhat = strlen(sWhat);
	const bool bIs = strncmp(Line.Text(), sWhat, uWhat) == 0 && Line.Text()[uWhat] == ' ';
	*pRest = bIs ? Line.From(uWhat + 1) : String();
	return bIs;
}

//The number at the start, and *pText is what is after it.
static int TakeNumber(String *pText)
{
	const int iNumber = atoi(pText->Text());
	const int iSpace = IndexOf(pText->Text(), ' ');
	*pText = (iSpace > 0) ? pText->From(iSpace + 1) : String();
	return iNumber;
}

//The solution is open, but not displayed yet.
void MainForm::LoadChoices(void)
{
	String Text;
	String Why;
	(void)FileTools::ReadText(this->UserPath(), &Text, &Why);
	const List<String> Lines = LinesOf(Text);
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		String Rest;
		if(TakeLine(Lines[uLine], "configuration", &Rest))
		{
			(void)this->Work.SelectConfiguration(Rest);
		}
		else if(TakeLine(Lines[uLine], "startup", &Rest) && this->Work.IndexOfPath(this->Work.FullPath(Rest)) >= 0)
		{
			this->Work.SetStartup(this->Work.IndexOfPath(this->Work.FullPath(Rest)));
		}
	}
}

//The tabs, breakpoints, watches and open nodes.
void MainForm::LoadUser(void)
{
	String Text;
	String Why;
	if(!FileTools::ReadText(this->UserPath(), &Text, &Why))
	{
		this->OpenFirst();
		return;
	}
	const List<String> Lines = LinesOf(Text);
	//First the breakpoints: a file that is opened displays its breakpoints.
	List<String> Watches;
	List<String> Open;
	String Rest;
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		if(TakeLine(Lines[uLine], "watch", &Rest))
		{
			Watches.Add(Rest);
		}
		else if(TakeLine(Lines[uLine], "open", &Rest))
		{
			Open.Add(this->Work.FullPath(Rest));
		}
		else if(TakeLine(Lines[uLine], "breakpoint", &Rest))
		{
			const int iLine = TakeNumber(&Rest);
			this->Target.ToggleBreakpoint(this->Work.FullPath(Rest).Text(), iLine);
		}
	}
	this->Values.SetWatches(Watches);
	this->Pane.SetOpenPaths(Open);
	Document *pCurrent = NULL;
	this->bFilling = true; //The tree does not follow each of them.
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		const bool bCurrent = TakeLine(Lines[uLine], "current", &Rest);
		if(bCurrent || TakeLine(Lines[uLine], "tab", &Rest))
		{
			const int iLine = TakeNumber(&Rest);
			Document *pDocument = this->OpenDocument(this->Work.FullPath(Rest), true);
			if(pDocument)
			{
				pDocument->Editor.GoToLine(iLine - 1);
				pCurrent = bCurrent ? pDocument : pCurrent;
			}
		}
	}
	this->bFilling = false;
	if(pCurrent)
	{
		(void)this->OpenDocument(pCurrent->Path());
		this->Follow();
	}
}

//Of a new project: its first form, or else its first source.
void MainForm::OpenFirst(void)
{
	const Project *pProject = (this->Work.Count() == 1) ? this->Work.At(0) : NULL;
	String First;
	for(uint uFile = 0; pProject && uFile < pProject->Files().Count(); uFile++)
	{
		const String &File = pProject->Files()[uFile];
		if(FormFile::IsFormFile(File))
		{
			First = File;
			break;
		}
		First = (First.IsEmpty() && pProject->IsCompiled(File) && !pProject->IsMade(File)) ? File : First;
	}
	if(!First.IsEmpty())
	{
		(void)this->OpenDocument(pProject->FullPath(First), true);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Opening and closing.

Project *MainForm::ProjectOf(const String &Path)
{
	Project *pProject = Path.IsEmpty() ? NULL : this->Work.ProjectOf(Path);
	return (pProject && this->Work.IsAvailable(this->Work.IndexOf(pProject))) ? pProject : NULL;
}

String MainForm::ResourcesOf(const String &Path)
{
	const Project *pProject = this->ProjectOf(Path);
	return pProject ? pProject->ResourcesPath(Path) : String();
}

//What "the project" is in the menus: that of the selected item while the tree has the focus, or that of the current file, or else the startup project.
Project *MainForm::CurrentProject(void)
{
	const TreeItem *pItem = this->Pane.Selected();
	Project *pSelected = (pItem && pItem->iProject >= 0 && this->Work.IsAvailable(pItem->iProject)) ? this->Work.At(pItem->iProject) : NULL;
	Project *pDocument = this->Current() ? this->ProjectOf(this->Current()->Path()) : NULL;
	Project *pStartup = (this->Work.Startup() && this->Work.IsAvailable(this->Work.StartupIndex())) ? this->Work.Startup() : NULL;
	return (pSelected && (this->Pane.Focused() || !pDocument)) ? pSelected : pDocument ? pDocument : pStartup;
}

bool MainForm::OpenSolution(const String &Path)
{
	String Why;
	{
		Solution Test; //Before the old one is closed.
		if(!Test.Load(Path.Text(), &Why, false))
		{
			this->ShowError(Why);
			return false;
		}
	}
	if(!this->CloseSolution())
	{
		return false;
	}
	if(!this->Work.Load(Path.Text(), &Why))
	{
		this->ShowError(Why);
		return false;
	}
	this->LoadChoices();
	for(int iTab = 0; iTab < OUTPUT_COUNT; iTab++)
	{
		this->Output.ClearText((OUTPUTTAB)iTab);
	}
	this->Output.Errors.ClearEntries();
	(void)SetCurrentDirectory(this->Work.Directory().Text()); //The dialogs start there.
	this->RememberFiles();
	this->ShowSolution();
	this->AddRecent(this->Work.MainPath());
	this->MakeAllCode();
	this->LoadUser();
	if(!this->Current())
	{
		(void)this->Pane.Focus();
	}
	this->UpdateState();
	this->Watch.Start();
	return true;
}

bool MainForm::CloseSolution(void)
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
	this->SaveUser();
	(void)this->CloseAll();
	this->Watch.Stop();
	this->Work.Clear();
	this->Completion.Restart();
	this->Target.RemoveBreakpoints();
	this->Values.SetWatches(List<String>());
	this->SearchBox.SetText("");
	this->ShowSolution();
	this->UpdateState();
	return true;
}

//The tree and the lists in the toolbar, after the projects are others.
void MainForm::ShowSolution(void)
{
	this->Pane.Fill();
	this->bFilling = true;
	this->ConfigurationBox.Clear();
	const List<String> Names = this->Work.ConfigurationNames();
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		const int iItem = this->ConfigurationBox.Add(Names[uName].Text());
		if(Names[uName].Is(this->Work.Configuration().Text()))
		{
			this->ConfigurationBox.SetSelectedIndex(iItem);
		}
	}
	this->StartupBox.Clear();
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		(void)this->StartupBox.Add(this->Work.At(uProject)->Name.Text());
	}
	this->StartupBox.SetSelectedIndex(this->Work.Count() ? (int)this->Work.StartupIndex() : -1);
	this->bFilling = false;
}

bool MainForm::SaveProject(Project *pProject)
{
	String Why;
	const bool bOK = pProject->Save(&Why);
	if(!bOK)
	{
		this->ShowError(Why);
	}
	(void)pProject->ReadFiles();
	(void)this->Work.SelectConfiguration(String(this->Work.Configuration())); //It can have others now.
	this->RememberFiles();
	this->ShowSolution();
	this->UpdateState();
	return bOK;
}

//False if there was no file for it, and the user does not want one.
bool MainForm::SaveSolution(void)
{
	String Why;
	if(!this->Work.IsSaved())
	{
		SaveFileDialog Dialog;
		Dialog.SetExtensions(SOLUTION_EXTENSION);
		Dialog.SetDefaultExtension(SOLUTION_EXTENSION);
		Dialog.SetDirectory(Files::Directory(this->Work.Directory()).Text());
		Dialog.SetFileName((this->Work.Name() + SOLUTION_EXTENSION).Text());
		if(Dialog.ShowDialog(this) != DIALOG_OK)
		{
			return false;
		}
		const String Path(Dialog.FileName());
		this->Work.Path = Files::Extension(Path).IsSameName(SOLUTION_EXTENSION) ? Path : Path + SOLUTION_EXTENSION;
		this->AddRecent(this->Work.Path);
	}
	const bool bOK = this->Work.Save(&Why);
	if(!bOK)
	{
		this->ShowError(Why);
	}
	this->RememberFiles();
	this->ShowSolution();
	this->UpdateState();
	return bOK;
}

void MainForm::AddToSolution(const String &Path)
{
	String Why;
	if(this->Work.IndexOfPath(Path) >= 0)
	{
		this->ShowError(Path + " is in the solution already.");
		return;
	}
	if(!this->Work.IsSaved() && !this->SaveSolution())
	{
		return;
	}
	if(!this->Work.Add(Path, &Why))
	{
		this->Work.Remove(this->Work.Count() - 1);
		this->ShowError(Why);
		return;
	}
	(void)this->Work.SelectConfiguration(String(this->Work.Configuration()));
	(void)this->SaveSolution();
	this->MakeAllCode();
	(void)this->Pane.SelectPath(Path);
}

//Next to the last one.
String MainForm::UsualLocation(void)
{
	if(this->Work.IsSaved())
	{
		return this->Work.Directory();
	}
	if(this->Recent.Count())
	{
		return Files::Directory(Files::Directory(this->Recent[0]));
	}
	char sPath[APPLICATION_MAX_PATH];
	return FullPath("\\" DEFAULT_PLACE, sPath) ? sPath : "C:\\" DEFAULT_PLACE;
}

void MainForm::MakeProject(bool bAdd)
{
	NewProjectForm Form(this->UsualLocation().Text(), this->Work.IsOpen(), bAdd);
	if(Form.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	if(Form.IsForSolution())
	{
		this->AddToSolution(Form.Created());
		this->OpenFormOf(this->Work.IndexOfPath(Form.Created()));
	}
	else{
		(void)this->OpenSolution(Form.CreatedSolution());
	}
}

//Of a project that was just added.
void MainForm::OpenFormOf(int iProject)
{
	const Project *pProject = (iProject >= 0) ? this->Work.At(iProject) : NULL;
	for(uint uFile = 0; pProject && uFile < pProject->Files().Count(); uFile++)
	{
		if(FormFile::IsFormFile(pProject->Files()[uFile]))
		{
			(void)this->OpenDocument(pProject->FullPath(pProject->Files()[uFile]));
			return;
		}
	}
}

void MainForm::OnNewProject(Component *pSender)
{
	this->MakeProject(false);
}

void MainForm::OnAddNewProject(Component *pSender)
{
	this->MakeProject(true);
}

void MainForm::OnAddProject(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetExtensions(PROJECT_EXTENSION);
	Dialog.SetDirectory(this->Work.Directory().Text());
	if(this->Work.IsOpen() && Dialog.ShowDialog(this) == DIALOG_OK)
	{
		this->AddToSolution(Dialog.FileName());
	}
}

void MainForm::OnOpenProject(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetExtensions(SOLUTION_EXTENSION ";" PROJECT_EXTENSION);
	Dialog.SetDirectory((this->Work.IsOpen() ? this->Work.Directory() : this->UsualLocation()).Text());
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		(void)this->OpenSolution(Dialog.FileName());
	}
}

void MainForm::OnCloseProject(Component *pSender)
{
	(void)this->CloseSolution();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//What other applications change, like an assistant over MCP: the files of the solution, and its projects.

static ui64 TimeOf(const String &Path)
{
	SYSFILEINFO Info;
	return FileSystem::GetFileInfo(Path.Text(), &Info) ? Files::TimeNumber(&Info.Modified) : 0;
}

static String NamesIn(const String &Directory)
{
	String Names;
	if(Files::DirectoryExists(Directory))
	{
		const List<String> Paths = Files::InDirectory(Directory);
		for(uint uPath = 0; uPath < Paths.Count(); uPath++)
		{
			Names += Paths[uPath] + "\n";
		}
	}
	return Names;
}

void MainForm::RememberFiles(void)
{
	this->ProjectTimes.Clear();
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		this->ProjectTimes.Add(TimeOf(this->Work.At(uProject)->Path));
	}
	this->uSolutionTime = this->Work.IsSaved() ? TimeOf(this->Work.Path) : 0;
	this->SolutionNames = NamesIn(this->Work.Directory());
}

//The .vdsln file was changed: its projects can be others.
void MainForm::ReloadSolution(void)
{
	String Why;
	const String Path = this->Work.Path;
	const String Configuration = this->Work.Configuration();
	const String Startup = this->Work.Startup() ? this->Work.Startup()->Path : String();
	{
		Solution Test;
		if(!Test.Load(Path.Text(), &Why, false))
		{
			this->ShowMessage(Why.Text()); //The one that is open stays.
			this->RememberFiles();
			return;
		}
	}
	(void)this->Work.Load(Path.Text(), &Why);
	(void)this->Work.SelectConfiguration(Configuration);
	this->Work.SetStartup((this->Work.IndexOfPath(Startup) >= 0) ? this->Work.IndexOfPath(Startup) : 0);
	this->RememberFiles();
	this->Completion.Restart();
	this->ShowSolution();
	this->MakeAllCode();
}

//True if one of the projects has other settings now.
bool MainForm::ReloadProjects(void)
{
	bool bAny = false;
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		if(TimeOf(this->Work.At(uProject)->Path) != this->ProjectTimes[uProject])
		{
			bAny = true;
			(void)this->Work.Reload(uProject);
		}
	}
	return bAny;
}

void MainForm::RefreshFiles(void)
{
	if(!this->Work.IsOpen())
	{
		return;
	}
	if(this->Work.IsSaved() && TimeOf(this->Work.Path) != this->uSolutionTime)
	{
		this->ReloadSolution();
		return;
	}
	const bool bSettings = this->ReloadProjects();
	bool bChanged = bSettings || !this->SolutionNames.Is(NamesIn(this->Work.Directory()).Text());
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		bChanged = (this->Work.IsAvailable(uProject) && this->Work.At(uProject)->ReadFiles()) || bChanged;
	}
	if(!bChanged)
	{
		return;
	}
	this->RememberFiles();
	if(bSettings)
	{
		this->ShowSolution();
		this->Completion.Restart();
	}
	else{
		this->Pane.Fill();
	}
	this->MakeAllCode();
	this->UpdateState();
}

void MainForm::OnWatch(Component *pSender)
{
	if(this->pBuild || this->bBusy || this->IsBusy() || !this->Work.IsOpen())
	{
		return;
	}
	const uint uNow = FileSystem::GetChanges(this->Work.Directory().Text()); //Before reading: a change meanwhile is seen the next time.
	if(uNow != this->uDiskChanges)
	{
		this->uDiskChanges = uNow;
		this->RefreshFiles();
		this->CheckDisk(true);
	}
}

void MainForm::OnRefresh(Component *pSender)
{
	this->RefreshFiles();
	this->Pane.Fill();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The choices in the toolbar.

void MainForm::OnConfiguration(Component *pSender)
{
	if(this->bFilling || this->ConfigurationBox.SelectedIndex() < 0)
	{
		return;
	}
	(void)this->Work.SelectConfiguration(this->ConfigurationBox.SelectedText());
	this->Completion.Restart(); //Another define can change everything.
	this->SaveUser();
	this->UpdateState();
	this->FocusDocument();
}

void MainForm::OnStartup(Component *pSender)
{
	if(!this->bFilling && this->StartupBox.SelectedIndex() >= 0)
	{
		this->SetStartup(this->StartupBox.SelectedIndex());
		this->FocusDocument();
	}
}

void MainForm::SetStartup(int iProject)
{
	this->Work.SetStartup(iProject);
	this->ShowSolution();
	this->SaveUser();
	this->UpdateState();
}

void MainForm::OnSetStartup(Component *pSender)
{
	if(this->CurrentProject())
	{
		this->SetStartup(this->Work.IndexOf(this->CurrentProject()));
	}
}

//The project has the new settings when OK was clicked. The next build sees what they change.
void MainForm::OnSettings(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Focused() ? this->Pane.Selected() : NULL;
	if(pItem && pItem->eKind == ITEM_SOLUTION)
	{
		this->EditSolution();
		return;
	}
	Project *pProject = this->CurrentProject();
	if(pProject)
	{
		SettingsForm Form(pProject);
		if(Form.ShowDialog(this) == DIALOG_OK)
		{
			(void)this->SaveProject(pProject);
			this->Completion.Restart(); //Another define can change everything.
		}
	}
}

//All that a solution has besides its projects is what they do not display.
void MainForm::EditSolution(void)
{
	char sIgnored[APPLICATION_MAX_PATH];
	snprintf(sIgnored, sizeof(sIgnored), "%s", SettingsForm::JoinList(this->Work.Ignored).Text());
	if(!InputBox::Show(this, "Solution", "Files and directories that no project displays, like *.log; Old\\:", sIgnored, sizeof(sIgnored)))
	{
		return;
	}
	this->Work.Ignored = SettingsForm::SplitList(sIgnored, true);
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		this->Work.At(uProject)->SolutionIgnored = this->Work.Ignored;
		(void)this->Work.At(uProject)->ReadFiles();
	}
	(void)this->SaveSolution();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The resources.

//A project without them gets the file when OK is clicked: next to its sources, so that they find Resources.h.
void MainForm::OnResources(Component *pSender)
{
	const Project *pProject = this->CurrentProject();
	if(pProject)
	{
		const String Path = pProject->ResourcesPath();
		this->EditResources(Path.IsEmpty() ? SourceDirectory(pProject) + "\\" RESOURCES_FILE : Path);
	}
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
	this->MakeResources(Resources);
	this->RefreshFiles();
	this->UpdateState();
}

//Now, and not only when it is built: then the names are completed.
void MainForm::MakeResources(const ResourceFile &Resources)
{
	String Before;
	String After;
	String Why;
	uint uLine = 0;
	const Project *pProject = this->ProjectOf(Resources.HeaderPath());
	(void)FileTools::ReadText(Resources.HeaderPath(), &Before, &Why);
	if(!Resources.Generate(pProject ? pProject->CodeOptions() : CODEOPTIONS(), &Why, &uLine))
	{
		this->ShowError(Why);
		return;
	}
	this->CheckDisk(false);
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
	const Project *pProject = this->ProjectOf(Path);
	if(!pProject)
	{
		return false;
	}
	if(ResourceFile::IsResourceFile(Path))
	{
		ResourceFile Resources;
		Resources.Start(Path);
		Header = Resources.HeaderPath();
		(void)FileTools::ReadText(Header, &Before, &Why);
		bOK = Resources.Load(Path, &Why, &uLine) && Resources.Generate(pProject->CodeOptions(), &Why, &uLine);
	}
	else if(FormFile::IsFormFile(Path))
	{
		FormFile Form;
		Form.Start(Path);
		Header = Form.HeaderPath();
		(void)FileTools::ReadText(Header, &Before, &Why);
		bOK = Form.Load(Path, &Why, &uLine) && Form.Generate(pProject->ResourcesPath(Path), pProject->CodeOptions(), &Why, &uLine);
	}
	//A mistake is one of the next build: it can still be typed.
	return bOK && FileTools::ReadText(Header, &After, &Why) && !After.Is(Before.Text());
}

//What is not there yet, or older than what it is made from. Without it, the names are not known.
void MainForm::MakeAllCode(void)
{
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		const Project &From = *this->Work.At(uProject);
		for(uint uFile = 0; uFile < From.Files().Count(); uFile++)
		{
			const String &File = From.Files()[uFile];
			const List<String> Made = Project::MadeFrom(File);
			if(!Made.Count())
			{
				continue;
			}
			const String Path = From.FullPath(File);
			const ui64 uTime = TimeOf(Path);
			if(TimeOf(From.FullPath(Made[0])) < uTime || TimeOf(From.FullPath(Made[1])) < uTime)
			{
				(void)this->MakeCode(Path);
			}
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The tree.

String MainForm::SelectedPath(void)
{
	const TreeItem *pItem = this->Pane.Selected();
	const bool bFile = pItem && (pItem->eKind == ITEM_FILE || pItem->eKind == ITEM_LINK || pItem->eKind == ITEM_MADE || pItem->eKind == ITEM_SOLUTIONFILE);
	return bFile ? pItem->Path : String();
}

//Where sources usually are.
String MainForm::SourceDirectory(const Project *pProject)
{
	const String Source = pProject->Directory() + "\\Source";
	return Files::DirectoryExists(Source) ? Source : pProject->Directory();
}

//Where a new file goes: the selected directory, or that of the selected file.
String MainForm::PickDirectory(void)
{
	const TreeItem *pItem = this->Pane.Selected();
	const Project *pProject = this->CurrentProject();
	if(!pProject)
	{
		return String();
	}
	if(pItem && pItem->iProject >= 0 && this->Work.At(pItem->iProject) == pProject)
	{
		if(pItem->eKind == ITEM_DIRECTORY)
		{
			return pItem->Path;
		}
		if(pItem->eKind == ITEM_FILE || pItem->eKind == ITEM_MADE)
		{
			return Files::Directory(pItem->Path);
		}
	}
	return SourceDirectory(pProject);
}

//The items are different for each kind of node, so they are made here.
void MainForm::OnPaneMenu(Component *pSender)
{
	ContextMenu *pMenu = &this->PaneMenu;
	pMenu->Clear();
	const TreeItem *pItem = this->Pane.Selected();
	if(!pItem)
	{
		pMenu->Add("&New project...", this, &MainForm::OnNewProject);
		pMenu->Add("&Open project or solution...", this, &MainForm::OnOpenProject);
		return;
	}
	const bool bIdle = !this->pBuild;
	const TREEITEMKIND eKind = pItem->eKind;
	if(eKind == ITEM_SOLUTION)
	{
		pMenu->Add("&Build solution", this, &MainForm::OnBuild)->SetEnabled(bIdle);
		pMenu->Add("&Rebuild solution", this, &MainForm::OnRebuild)->SetEnabled(bIdle);
		pMenu->Add("&Clean solution", this, &MainForm::OnClean)->SetEnabled(bIdle);
		pMenu->AddSeparator();
		ContextMenu *pAdd = pMenu->AddSubMenu("A&dd");
		pAdd->Add("&New project...", this, &MainForm::OnAddNewProject);
		pAdd->Add("&Existing project...", this, &MainForm::OnAddProject);
		pMenu->AddSeparator();
		pMenu->Add("Re&name...", this, &MainForm::OnRenameItem)->SetEnabled(this->Work.IsSaved());
		pMenu->Add("Open in E&xplore", this, &MainForm::OnExplore);
		pMenu->Add("&Properties...", this, &MainForm::OnSettings);
		return;
	}
	if(eKind == ITEM_PROJECT && !this->Work.IsAvailable(pItem->iProject))
	{
		pMenu->Add("Why is it &unavailable?", this, &MainForm::OnWhyUnavailable);
		pMenu->Add("Re&load", this, &MainForm::OnReloadItem);
		pMenu->Add("Remo&ve from the solution", this, &MainForm::OnDeleteItem);
		return;
	}
	if(eKind == ITEM_PROJECT)
	{
		pMenu->Add("&Build", this, &MainForm::OnBuildProject)->SetEnabled(bIdle);
		pMenu->Add("&Rebuild", this, &MainForm::OnRebuildProject)->SetEnabled(bIdle);
		pMenu->Add("&Clean", this, &MainForm::OnCleanProject)->SetEnabled(bIdle);
		pMenu->AddSeparator();
		pMenu->Add("&Set as startup project", this, &MainForm::OnSetStartup)->SetEnabled(pItem->iProject != (int)this->Work.StartupIndex());
		pMenu->AddSeparator();
	}
	if(eKind == ITEM_PROJECT || eKind == ITEM_DIRECTORY)
	{
		ContextMenu *pAdd = pMenu->AddSubMenu("A&dd");
		pAdd->Add("&New item...", this, &MainForm::OnNewFile);
		pAdd->Add("New f&orm...", this, &MainForm::OnNewForm);
		pAdd->Add("&Existing item...", this, &MainForm::OnAddFile);
		pAdd->Add("New &folder...", this, &MainForm::OnNewFolder);
		if(eKind == ITEM_PROJECT)
		{
			pMenu->Add("R&esources...", this, &MainForm::OnResources);
		}
		pMenu->AddSeparator();
	}
	const String Path = this->SelectedPath();
	if(!Path.IsEmpty())
	{
		pMenu->Add("&Open", this, &MainForm::OnOpenItem);
		if(FormFile::IsFormFile(Path) || ResourceFile::IsResourceFile(Path))
		{
			pMenu->Add("Open as &text", this, &MainForm::OnOpenAsText);
		}
	}
	const Project *pProject = (pItem->iProject >= 0) ? this->Work.At(pItem->iProject) : NULL;
	if(eKind == ITEM_FILE || eKind == ITEM_LINK || eKind == ITEM_DIRECTORY)
	{
		const String Relative = pProject->RelativePath(pItem->Path);
		const bool bCompiled = Project::IsCompiled(Project::KindOf(Relative));
		if(eKind != ITEM_DIRECTORY && bCompiled)
		{
			pMenu->Add("&Compile", this, &MainForm::OnCompileItem)->SetEnabled(bIdle && !pProject->IsExcluded(Relative));
		}
		if(eKind == ITEM_DIRECTORY || bCompiled || FormFile::IsFormFile(Relative) || ResourceFile::IsResourceFile(Relative))
		{
			pMenu->Add("E&xclude from the build", this, &MainForm::OnExclude)->SetChecked(pProject->IsExcluded(Relative));
		}
		pMenu->AddSeparator();
	}
	if(eKind == ITEM_PROJECT)
	{
		pMenu->Add("Open the project file as &text", this, &MainForm::OnOpenProjectFile);
		pMenu->Add("Remo&ve from the solution", this, &MainForm::OnDeleteItem)->SetEnabled(this->Work.IsSaved());
		pMenu->Add("Rena&me...", this, &MainForm::OnRenameItem);
	}
	else if(eKind == ITEM_LINK)
	{
		pMenu->Add("Remo&ve from the project", this, &MainForm::OnDeleteItem);
	}
	else if(eKind != ITEM_MADE)
	{
		pMenu->Add("&Delete", this, &MainForm::OnDeleteItem)->SetShortcut(KEY_DELETE, 0);
		pMenu->Add("Rena&me...", this, &MainForm::OnRenameItem)->SetShortcut(KEY_F2, 0);
	}
	pMenu->AddSeparator();
	pMenu->Add("Copy full pat&h", this, &MainForm::OnCopyPath);
	pMenu->Add("Open in Exp&lore", this, &MainForm::OnExplore);
	if(eKind == ITEM_PROJECT)
	{
		pMenu->Add("&Properties...", this, &MainForm::OnSettings);
	}
}

void MainForm::OnItemActivated(Component *pSender)
{
	if(!this->SelectedPath().IsEmpty())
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
	if(ResourceFile::IsResourceFile(Path))
	{
		this->EditResources(Path);
	}
	else if(!Path.IsEmpty())
	{
		(void)this->OpenDocument(Path);
	}
}

void MainForm::OnOpenAsText(Component *pSender)
{
	const String Path = this->SelectedPath();
	Document *pDocument = Path.IsEmpty() ? NULL : this->OpenDocument(Path);
	if(pDocument && pDocument->IsDesigned())
	{
		(void)this->ShowDesign(pDocument, false);
	}
}

void MainForm::OnOpenProjectFile(Component *pSender)
{
	if(this->CurrentProject())
	{
		(void)this->OpenDocument(this->CurrentProject()->Path);
	}
}

void MainForm::OnWhyUnavailable(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	if(pItem && pItem->iProject >= 0)
	{
		this->ShowError(this->Work.Reason(pItem->iProject));
	}
}

void MainForm::OnReloadItem(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	if(pItem && pItem->iProject >= 0)
	{
		const int iProject = pItem->iProject;
		const bool bOK = this->Work.Reload(iProject);
		this->RememberFiles();
		this->ShowSolution();
		this->MakeAllCode();
		if(!bOK)
		{
			this->ShowError(this->Work.Reason(iProject));
		}
	}
}

void MainForm::OnCopyPath(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	if(pItem)
	{
		(void)Clipboard::SetText(pItem->Path.Text(), pItem->Path.Length());
	}
}

void MainForm::OnExplore(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	char sExplore[APPLICATION_MAX_PATH];
	if(pItem && FindSystemFile(EXPLORE, sExplore))
	{
		const String Directory = (pItem->eKind == ITEM_DIRECTORY) ? pItem->Path : pItem->Path.IsEmpty() ? this->Work.Directory() : Files::Directory(pItem->Path);
		char sWord[PATH_ARGUMENT_SIZE] = "";
		uint uId;
		(void)AddArgument(sWord, sizeof(sWord), Directory.Text());
		(void)StartApplication(sExplore, sWord, &uId);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The search box above it.

void MainForm::OnSearch(Component *pSender)
{
	this->Pane.SetFilter(this->SearchBox.Text());
}

void MainForm::OnSearchKey(Component *pSender)
{
	this->bPane = true;
	this->PlaceControls();
	this->SearchBox.SelectAll();
	(void)this->SearchBox.Focus();
}

void MainForm::OnCollapseAll(Component *pSender)
{
	this->Pane.CollapseAll();
}

//The item of the current file.
void MainForm::OnSync(Component *pSender)
{
	if(this->Current() && !this->Current()->Path().IsEmpty())
	{
		this->SearchBox.SetText("");
		this->bPane = true;
		this->PlaceControls();
		(void)this->Pane.SelectPath(this->Current()->Path());
		(void)this->Pane.Focus();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//New files.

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
	const String Directory = this->PickDirectory();
	char sName[APPLICATION_MAX_PATH] = "";
	if(Directory.IsEmpty() || !InputBox::Show(this, "Add new item", (String("Name of the file in ") + this->Work.RelativePath(Directory)
		+ ", like Tools.cpp:").Text(), sName, sizeof(sName)) || !sName[0])
	{
		return;
	}
	char sPath[APPLICATION_MAX_PATH];
	SYSFILEINFO Info;
	if(!FullPath((Directory + "\\" + sName).Text(), sPath) || FileSystem::GetFileInfo(sPath, &Info))
	{
		this->ShowError(String(sName) + " exists already, or its path is too long.");
		return;
	}
	String Why;
	if(!FileTools::MakeDirectory(Files::Directory(sPath), &Why) || !FileTools::WriteText(sPath, NewText(Files::Name(sPath)), &Why))
	{
		this->ShowError(Why);
		return;
	}
	this->RefreshFiles();
	(void)this->OpenDocument(sPath);
	(void)this->Pane.SelectPath(sPath);
}

//The three files of a form: what is on it, and the class of the application with its code.
void MainForm::OnNewForm(Component *pSender)
{
	const String Directory = this->PickDirectory();
	char sName[APPLICATION_MAX_PATH] = "";
	if(Directory.IsEmpty() || !InputBox::Show(this, "Add new form", "Name of the class, like SettingsForm:", sName, sizeof(sName)) || !sName[0])
	{
		return;
	}
	if(!CodeFile::IsName(sName) || ControlTypes::IsReserved(sName) || ControlTypes::Find(sName))
	{
		this->ShowError(String("\"") + sName + "\" can not be the name of a form. Use letters, digits and _, like SettingsForm.");
		return;
	}
	const String Base = Directory + "\\" + sName;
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
		+ " {\r\npublic:\r\n" + this->Chosen.Indent() + Class + "(void);\r\n};\r\n\r\n";
	const Project *pProject = this->CurrentProject();
	const String First = (pProject && pProject->bSystem) ? "#include \"Common/STDLib.H\"\r\n#include \"Common/String.H\"\r\n\r\n" : "";
	const String Body = NewText(Class + ".cpp") + First + "#include \"" + Class + ".h\"\r\n\r\n" CODEFILE_LINE "\r\n" + Class + "::" + Class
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
	(void)this->MakeCode(Form.Path);
	this->RefreshFiles();
	this->Completion.Restart();
	(void)this->OpenDocument(Form.Path);
	(void)this->Pane.SelectPath(Form.Path);
}

//A file of another place is copied, or stays there with a link to it.
void MainForm::OnAddFile(Component *pSender)
{
	Project *pProject = this->CurrentProject();
	const String Directory = this->PickDirectory();
	OpenFileDialog Dialog;
	Dialog.SetDirectory(Directory.Text());
	if(!pProject || Dialog.ShowDialog(this) != DIALOG_OK)
	{
		return;
	}
	const String Path(Dialog.FileName());
	if(pProject->FindFile(pProject->RelativePath(Path)))
	{
		this->ShowError(Files::Name(Path) + " is in the project already.");
		return;
	}
	const String To = Directory + "\\" + Files::Name(Path);
	const int iAnswer = MessageBox::Show(this, (String("Copy ") + Files::Name(Path) + " to " + Directory
		+ "?\n\nWith \"No\" it stays where it is, and the project gets a link to it.").Text(), TOS_APP_NAME, MB_YESNOCANCEL, ICON_QUESTION);
	String Why;
	if(iAnswer == DIALOG_YES)
	{
		if(Files::Exists(To) || !FileTools::CopyFile(Path, To, &Why))
		{
			this->ShowError(Why.IsEmpty() ? To + " exists already." : Why);
			return;
		}
		this->RefreshFiles();
		(void)this->Pane.SelectPath(To);
	}
	else if(iAnswer == DIALOG_NO)
	{
		pProject->Links.Add(pProject->RelativePath(Path));
		(void)this->SaveProject(pProject);
		(void)this->Pane.SelectPath(Path);
	}
}

void MainForm::OnNewFolder(Component *pSender)
{
	const String Directory = this->PickDirectory();
	char sName[FILE_MAX_NAME] = "";
	String Why;
	if(Directory.IsEmpty() || !InputBox::Show(this, "New folder", (String("Name of the folder in ") + this->Work.RelativePath(Directory) + ":").Text(), sName,
		sizeof(sName)) || !sName[0])
	{
		return;
	}
	const String Path = Directory + "\\" + sName;
	if(!FileTools::MakeDirectory(Path, &Why))
	{
		this->ShowError(Why);
		return;
	}
	this->RefreshFiles();
	(void)this->Pane.SelectPath(Path);
}

void MainForm::OnExclude(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	if(pItem && (pItem->eKind == ITEM_FILE || pItem->eKind == ITEM_LINK || pItem->eKind == ITEM_DIRECTORY))
	{
		const String Path = pItem->Path;
		Project *pProject = this->Work.At(pItem->iProject);
		const String Relative = pProject->RelativePath(Path);
		const bool bWas = pProject->IsExcluded(Relative);
		pProject->SetExcluded(Relative, !bWas);
		if(bWas && pProject->IsExcluded(Relative))
		{
			this->ShowError(Relative + " is excluded by its directory, or by a pattern in the properties of the project.");
		}
		(void)this->SaveProject(pProject);
		(void)this->Pane.SelectPath(Path);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Changes on the disk.

//The same path, or something in that directory.
static bool IsIn(const String &Path, const String &Directory)
{
	return Path.IsSameName(Directory.Text()) || (Path.Length() > Directory.Length() && Path.Text()[Directory.Length()] == '\\'
		&& Path.Start(Directory.Length()).IsSameName(Directory.Text()));
}

//What was made from a form that gets another name, or goes away. Without the form it would be compiled as a source of its own.
void MainForm::DeleteMade(const String &Path)
{
	const List<String> Made = Project::MadeFrom(Path);
	for(uint uMade = 0; uMade < Made.Count(); uMade++)
	{
		const int iTab = this->IndexOfPath(Made[uMade]);
		if(iTab >= 0)
		{
			this->RemoveDocument(iTab);
		}
		(void)FileSystem::DeleteFile(Made[uMade].Text());
	}
}

//A file or directory gets another path. Tabs stay as they are, with what was not saved, and so do breakpoints and what the project knows about it.
bool MainForm::MovePath(const String &From, const String &To)
{
	SYSFILEINFO Info;
	FILEOPERATION Operation;
	memset(&Operation, 0, sizeof(Operation));
	if(!From.IsSameName(To.Text()) && FileSystem::GetFileInfo(To.Text(), &Info))
	{
		this->ShowError(To + " exists already.");
		return false;
	}
	const bool bSameDirectory = Files::Directory(From).IsSameName(Files::Directory(To).Text());
	if(!(bSameDirectory ? FileSystem::Rename(From.Text(), To.Text()) : FileSystem::Move(From.Text(), To.Text(), &Operation)))
	{
		this->ShowError(From + " could not be moved: " + (bSameDirectory ? FileSystem::LastErrorText() : FileSystem::ErrorText(Operation.uError)) + ".");
		return false;
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		if(IsIn(pDocument->Path(), From))
		{
			this->ReadBreakpoints(pDocument);
			pDocument->SetPath(To + pDocument->Path().From(From.Length()));
			this->ShowTabText(uDocument);
		}
	}
	List<String> Paths;
	for(uint uBreakpoint = 0; uBreakpoint < this->Target.BreakpointCount(); uBreakpoint++)
	{
		const String &Path = this->Target.BreakpointAt(uBreakpoint).Path;
		if(IsIn(Path, From) && !(Paths.Count() && Paths[Paths.Count() - 1].IsSameName(Path.Text())))
		{
			Paths.Add(Path);
		}
	}
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		this->MoveBreakpoints(Paths[uPath], To + Paths[uPath].From(From.Length()));
	}
	this->DeleteMade(From);
	Project *pFrom = this->ProjectOf(From);
	Project *pTo = this->ProjectOf(To);
	if(pFrom)
	{
		//In another project it is compiled again.
		const uint uExcluded = pFrom->Excluded.Count();
		const String Before = SettingsForm::JoinList(pFrom->Excluded);
		pFrom->HasMoved(pFrom->RelativePath(From), (pFrom == pTo) ? pFrom->RelativePath(To) : String());
		if(uExcluded && !Before.Is(SettingsForm::JoinList(pFrom->Excluded).Text()))
		{
			(void)this->SaveProject(pFrom);
		}
	}
	(void)this->MakeCode(To);
	this->RefreshFiles();
	(void)this->Pane.SelectPath(To);
	this->UpdateState();
	return true;
}

//The file of a project or solution, and its name.
void MainForm::RenameSolutionItem(const TreeItem &Item, const String &Name)
{
	const String Path = Item.Path;
	const String To = Files::Directory(Path) + "\\" + Name + Files::Extension(Path);
	const int iProject = Item.iProject;
	const bool bSolution = Item.eKind == ITEM_SOLUTION;
	if(!Path.Is(To.Text()) && ((!Path.IsSameName(To.Text()) && Files::Exists(To)) || !FileSystem::Rename(Path.Text(), To.Text())))
	{
		this->ShowError(To + " is not possible: it exists already, or it is not a valid name.");
		return;
	}
	const String OldUser = this->UserPath();
	if(bSolution)
	{
		this->Work.Path = To;
	}
	else{
		Project *pProject = this->Work.At(iProject);
		pProject->Path = To;
		pProject->Name = Name;
		(void)this->SaveProject(pProject);
	}
	(void)FileSystem::Rename(OldUser.Text(), this->UserPath().Text()); //Only when it is another one, and there.
	if(this->Work.IsSaved())
	{
		(void)this->SaveSolution();
	}
	this->AddRecent(this->Work.MainPath());
	(void)this->Pane.SelectPath(To);
}

void MainForm::OnRenameItem(Component *pSender)
{
	const TreeItem *pSelected = this->Pane.Selected();
	if(!pSelected || pSelected->eKind == ITEM_MADE || pSelected->eKind == ITEM_LINK || pSelected->Path.IsEmpty())
	{
		return;
	}
	const TreeItem Item = *pSelected; //A copy: the tree can be made again while the dialog is open.
	const bool bNoExtension = Item.eKind == ITEM_SOLUTION || Item.eKind == ITEM_PROJECT;
	const String Old = (Item.eKind == ITEM_PROJECT) ? this->Work.At(Item.iProject)->Name : bNoExtension ? this->Work.Name() : Files::Name(Item.Path);
	char sName[FILE_MAX_NAME];
	snprintf(sName, sizeof(sName), "%s", Old.Text());
	if(!InputBox::Show(this, "Rename", "New name:", sName, sizeof(sName)) || !sName[0] || Old.Is(sName))
	{
		return;
	}
	if(IndexOf(sName, '\\') >= 0 || IndexOf(sName, '/') >= 0)
	{
		this->ShowError("A name has no \"\\\". Drag it to put it in another directory.");
	}
	else if(bNoExtension)
	{
		this->RenameSolutionItem(Item, sName);
	}
	else{
		(void)this->MovePath(Item.Path, Files::Directory(Item.Path) + "\\" + sName);
	}
}

//A project only leaves the solution, and a link the project. Everything else goes to the Trash Bin.
void MainForm::OnDeleteItem(Component *pSender)
{
	const TreeItem *pSelected = this->Pane.Selected();
	if(!pSelected)
	{
		return;
	}
	const TreeItem Item = *pSelected;
	if(Item.eKind == ITEM_PROJECT && this->Work.IsSaved())
	{
		if(MessageBox::Show(this, (this->Work.At(Item.iProject)->Name + " will be removed from the solution. Its files stay on the disk.").Text(), TOS_APP_NAME,
			MB_OKCANCEL, ICON_QUESTION) == DIALOG_OK)
		{
			this->Work.Remove(Item.iProject);
			(void)this->SaveSolution();
			this->Completion.Restart();
		}
	}
	else if(Item.eKind == ITEM_LINK)
	{
		Project *pProject = this->Work.At(Item.iProject);
		(void)this->Pane.SelectNext();
		pProject->HasMoved(pProject->RelativePath(Item.Path), String());
		(void)this->SaveProject(pProject);
	}
	else if(Item.eKind == ITEM_FILE || Item.eKind == ITEM_DIRECTORY || Item.eKind == ITEM_SOLUTIONFILE)
	{
		this->DeletePath(Item.Path);
	}
}

void MainForm::DeletePath(const String &Path)
{
	const String Name = Files::Name(Path);
	const bool bTrash = TrashBin::CanPut(Path.Text());
	bool bModified = false;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		bModified = bModified || (IsIn(this->Documents[uDocument]->Path(), Path) && this->Documents[uDocument]->IsModified());
	}
	const String Question = Name + (bTrash ? " goes to the Trash Bin." : " will be deleted for good: this can not go to the Trash Bin.")
		+ (bModified ? "\n\nIt has changes that are not saved." : "");
	if(MessageBox::Show(this, Question.Text(), TOS_APP_NAME, MB_OKCANCEL, ICON_WARNING) != DIALOG_OK)
	{
		return;
	}
	FILEOPERATION Operation;
	memset(&Operation, 0, sizeof(Operation));
	const bool bDeleted = bTrash ? TrashBin::Put(Path.Text(), &Operation) : FileSystem::DeleteTree(Path.Text(), &Operation);
	if(!bDeleted && Operation.uError != SFSERROR_NOT_FOUND && Operation.uError != SFSERROR_PATH_NOT_FOUND)
	{
		this->ShowError(String(Operation.sFailed) + " " + Operation.sPath + ":\n" + FileSystem::ErrorText(Operation.uError) + ".");
		return;
	}
	for(uint uDocument = this->Documents.Count(); uDocument > 0; uDocument--)
	{
		if(IsIn(this->Documents[uDocument - 1]->Path(), Path))
		{
			this->RemoveDocument(uDocument - 1);
		}
	}
	this->DeleteMade(Path);
	this->Target.SetBreakpoints(Path.Text(), List<uint>());
	(void)this->Pane.SelectNext(); //So that Del can go on.
	Project *pProject = this->ProjectOf(Path);
	if(pProject && pProject->Excluded.Count())
	{
		pProject->HasMoved(pProject->RelativePath(Path), String());
		(void)this->SaveProject(pProject);
	}
	this->RefreshFiles();
	this->ShowMessage((Name + ((bDeleted && bTrash) ? " is in the Trash Bin now." : " was deleted.")).Text());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Files and directories can be dragged to another directory, also of another project.

//Where what is dragged goes, empty if it can not.
String MainForm::DropPath(void)
{
	const TreeItem *pTo = this->Pane.DropItem();
	const TreeItem *pFrom = this->Pane.Selected();
	if(!pTo || !pFrom || (pFrom->eKind != ITEM_FILE && pFrom->eKind != ITEM_DIRECTORY && pFrom->eKind != ITEM_SOLUTIONFILE))
	{
		return String();
	}
	const String Directory = (pTo->eKind == ITEM_DIRECTORY) ? pTo->Path
		: ((pTo->eKind == ITEM_PROJECT && this->Work.IsAvailable(pTo->iProject)) || pTo->eKind == ITEM_FILE) ? Files::Directory(pTo->Path) : String();
	const bool bPossible = !Directory.IsEmpty() && !Directory.IsSameName(Files::Directory(pFrom->Path).Text()) && !IsIn(Directory, pFrom->Path);
	return bPossible ? Directory + "\\" + Files::Name(pFrom->Path) : String();
}

void MainForm::OnDragItem(Component *pSender)
{
	const TreeItem *pItem = this->Pane.Selected();
	if(pItem && (pItem->eKind == ITEM_FILE || pItem->eKind == ITEM_DIRECTORY || pItem->eKind == ITEM_SOLUTIONFILE))
	{
		this->DoDragDrop(&this->Pane);
	}
}

void MainForm::OnItemOver(Component *pSender)
{
	const String To = this->DropPath();
	this->SetDragEffect(To.IsEmpty() ? DRAG_NONE : DRAG_MOVE);
	this->SetDragText((String("Move to ") + Files::Name(Files::Directory(To))).Text());
}

void MainForm::OnDrop(Component *pSender)
{
	const String To = this->DropPath();
	if(!To.IsEmpty())
	{
		const String From = this->Pane.Selected()->Path; //A copy: the tree is made again.
		(void)this->MovePath(From, To);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
