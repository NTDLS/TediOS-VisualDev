////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORMBUILD_CPP_
#define _VISUALDEV_MAINFORMBUILD_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: building and running, and what they print. See MainFormDebug.cpp for debugging.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "MainForm.h"
#include "Resources.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define BUILDER			VISUALDEV_DIRECTORY "\\VdBuild" APPLICATION_EXTENSION
#define CONSOLE			APPS_DIRECTORY "\\Cmd\\Cmd" APPLICATION_EXTENSION
#define READ_SIZE		4096
#define MAX_READS		16		//In one tick, so that the form also does something else.
#define SEARCH_TIME		20		//Milliseconds in one tick.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static String Quoted(const String &Path)
{
	char sWord[PATH_ARGUMENT_SIZE] = "";
	(void)AddArgument(sWord, sizeof(sWord), Path.Text());
	return String(sWord);
}

bool MainForm::Build(const Project *pOnly, const String &Option, AFTERBUILD eAfter)
{
	if(!this->Work.IsOpen() || this->pBuild)
	{
		return false;
	}
	if(!this->SaveAll() || !this->StopApplication(true)) //The linker can not replace it while it runs.
	{
		return false;
	}
	char sBuilder[APPLICATION_MAX_PATH];
	if(!FindSystemFile(BUILDER, sBuilder))
	{
		this->ShowError("\\" BUILDER " was not found. It comes with TightOS.");
		return false;
	}
	if(this->Chosen.bShowOutput)
	{
		this->bOutput = true;
		this->PlaceControls();
		this->Output.Show(OUTPUT_BUILD);
	}
	this->Output.ClearText(OUTPUT_BUILD);
	this->Output.Errors.ClearEntries();
	this->BuildLine = String();
	this->BuildNames.Clear();
	this->eAfterBuild = eAfter;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->Documents[uDocument]->Editor.ClearMarks(LINEMARK_ERROR | LINEMARK_WARNING);
	}

	this->pBuild = new PipedProcess();
	String Command = Quoted(this->Work.MainPath()) + " /configuration " + Quoted(this->Work.Configuration());
	Command += pOnly ? String(" /project ") + Quoted(pOnly->Path) : String();
	const uint uResult = this->pBuild->Start(sBuilder, (Command + Option).Text());
	if(uResult != PROCESS_EXITED)
	{
		delete this->pBuild;
		this->pBuild = NULL;
		this->ShowError(String("vdbuild ") + StartErrorText(uResult) + ".");
		return false;
	}
	this->ShowMessage("Building...");
	this->Poll.Start();
	this->UpdateState();
	return true;
}

//The startup project, and those whose libraries it uses.
bool MainForm::BuildStartup(AFTERBUILD eAfter)
{
	Project *pStartup = this->Work.Startup();
	if(!pStartup || !this->Work.IsAvailable(this->Work.StartupIndex()))
	{
		this->ShowMessage("There is no startup project.");
		return false;
	}
	if(pStartup->IsLibrary())
	{
		this->ShowError(pStartup->Name + " is a library, which can not run by itself. Choose another startup project in the toolbar.");
		return false;
	}
	return this->Build(pStartup, String(), eAfter);
}

//Of what was printed, only whole lines.
void MainForm::ReadErrors(const char *sText)
{
	for(; *sText; sText++)
	{
		if(*sText == '\n')
		{
			this->ReadErrorLine(this->BuildLine);
			this->BuildLine = String();
		}
		else if(*sText != '\r')
		{
			this->BuildLine += *sText;
		}
	}
	this->Output.Errors.ShowEntries();
}

void MainForm::ReadErrorLine(const String &Line)
{
	static const char gStarted[] = "Build started: Project: ";
	const char *sText = Line.Text();
	const uint uNumber = OutputPane::ReadNumberOf(&sText);
	const int iStarted = InStr(gStarted, sText);
	if(iStarted >= 0 && *sText == '-')
	{
		sText += iStarted + strlen(gStarted);
		const int iEnd = InStr(", Configuration: ", sText);
		while(this->BuildNames.Count() <= uNumber)
		{
			this->BuildNames.Add(String());
		}
		this->BuildNames[uNumber] = String(sText, (iEnd >= 0) ? iEnd : strlen(sText));
		return;
	}
	ERRORENTRY New;
	if(OutputPane::ReadError(Line, &New))
	{
		New.Project = (uNumber < this->BuildNames.Count()) ? this->BuildNames[uNumber] : String();
		this->Output.Errors.AddEntry(New);
	}
}

void MainForm::ReadBuild(void)
{
	char sText[READ_SIZE + 1];
	for(int iRead = 0; iRead < MAX_READS; iRead++)
	{
		const uint uBytes = this->pBuild->Read(sText, READ_SIZE, 0);
		if(uBytes == PIPE_TIMEOUT)
		{
			return;
		}
		if(uBytes == 0 || uBytes == PIPE_ERROR)
		{
			int iExitCode = 1;
			const uint uResult = this->pBuild->Close(&iExitCode);
			delete this->pBuild;
			this->pBuild = NULL;
			this->EndBuild((uResult == PROCESS_EXITED) ? iExitCode : 1);
			return;
		}
		sText[uBytes] = '\0';
		this->Output.Append(OUTPUT_BUILD, sText);
		this->ReadErrors(sText);
	}
}

void MainForm::EndBuild(int iExitCode)
{
	this->ReadErrors("\n");
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->MarkErrors(this->Documents[uDocument]);
	}
	//The last line has the counts.
	String Last;
	for(int iLine = this->Output.LineCount(OUTPUT_BUILD) - 1; iLine >= 0 && Last.IsEmpty(); iLine--)
	{
		Last = this->Output.Line(OUTPUT_BUILD, iLine);
	}
	const char *sLast = Last.Text();
	while(*sLast == '=' || *sLast == ' ')
	{
		sLast++;
	}
	const int iEnd = InStr(" ====", sLast);
	this->ShowMessage(String(sLast, (iEnd >= 0) ? iEnd : strlen(sLast)).Text());
	const AFTERBUILD eAfter = this->eAfterBuild;
	this->eAfterBuild = AFTER_NOTHING;
	if(this->Output.Errors.ErrorCount() && this->Chosen.bShowErrors)
	{
		this->bOutput = true;
		this->PlaceControls();
		this->Output.Show(OUTPUT_ERRORS);
	}
	this->UpdateState();
	if(iExitCode == 0 && eAfter != AFTER_NOTHING)
	{
		this->Run(eAfter);
	}
}

void MainForm::OnStopBuild(Component *pSender)
{
	if(this->pBuild)
	{
		delete this->pBuild; //Ends it, and the compilers that it runs.
		this->pBuild = NULL;
		this->eAfterBuild = AFTER_NOTHING;
		this->Output.Append(OUTPUT_BUILD, "\nThe build was stopped.\n");
		this->ShowMessage("The build was stopped.");
		this->UpdateState();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Running.

bool MainForm::IsRunning(void)
{
	if(this->uConsoleId && WaitProcess(this->uConsoleId, 0, NULL) != PROCESS_RUNNING)
	{
		this->uConsoleId = 0;
	}
	return this->pApplication || this->uConsoleId;
}

//AFTER_EXECUTE runs it on its own, the others debug it: one with forms gives its text to the output then. One without gets a form with a console,
//	which stays until a key is pressed.
void MainForm::Run(AFTERBUILD eHow)
{
	const Project *pStartup = this->Work.Startup();
	if(!pStartup)
	{
		return;
	}
	const String Path = pStartup->OutputPath();
	const String Arguments = pStartup->Arguments;
	const String Name = Files::Name(Path);
	const bool bDebug = eHow != AFTER_EXECUTE;
	this->bDebugged = false;
	if(bDebug && !this->PrepareDebugger(Path, eHow))
	{
		return;
	}
	uint uResult;
	this->RunningName = Name;
	const String Directory = pStartup->Directory();	//It starts in that of its project.
	if(!IsFormApplication(Path.Text()))
	{
		char sConsole[APPLICATION_MAX_PATH];
		if(!FindSystemFile(CONSOLE, sConsole))
		{
			this->StopDebugger();
			this->ShowError("\\" CONSOLE " was not found. It comes with TightOS.");
			return;
		}
		String Command = Quoted(Path);
		Command += Arguments.IsEmpty() ? String() : String(" ") + Arguments;
		uint uId = 0;
		uResult = StartApplication(sConsole, Command.Text(), &uId, Directory.Text());
		this->uConsoleId = (uResult == PROCESS_EXITED) ? uId : 0;
	}
	else if(!bDebug)
	{
		uint uId;
		uResult = StartApplication(Path.Text(), Arguments.Text(), &uId, Directory.Text());
	}
	else{
		this->pApplication = new PipedProcess();
		uResult = this->pApplication->Start(Path.Text(), Arguments.Text(), NULL, 0, Directory.Text());
		if(uResult == PROCESS_EXITED)
		{
			this->Output.Append(OUTPUT_DEBUG, (Name + " has started.\n").Text());
		}
		else{
			delete this->pApplication;
			this->pApplication = NULL;
		}
	}
	if(uResult != PROCESS_EXITED)
	{
		this->StopDebugger();
		this->ShowError(Name + " " + StartErrorText(uResult) + ".");
	}
	else if(bDebug)
	{
		this->Output.Show(OUTPUT_DEBUG);
		this->HasContinued();
	}
	this->Poll.Start();
	this->UpdateState();
}

void MainForm::ReadApplication(void)
{
	char sText[READ_SIZE + 1];
	for(int iRead = 0; iRead < MAX_READS; iRead++)
	{
		const uint uBytes = this->pApplication->Read(sText, READ_SIZE, 0);
		if(uBytes == PIPE_TIMEOUT)
		{
			return;
		}
		if(uBytes == 0 || uBytes == PIPE_ERROR)
		{
			int iExitCode = 0;
			const uint uResult = this->pApplication->Close(&iExitCode);
			delete this->pApplication;
			this->pApplication = NULL;
			if(this->bDebugged)
			{
				sText[0] = '\0'; //The debugger says it.
			}
			else if(uResult == PROCESS_EXITED)
			{
				snprintf(sText, sizeof(sText), "%s has exited with code %d.\n", this->RunningName.Text(), iExitCode);
			}
			else{
				snprintf(sText, sizeof(sText), "%s %s.\n", this->RunningName.Text(), (uResult == PROCESS_CRASHED) ? "has crashed" : "was terminated");
			}
			this->Output.Append(OUTPUT_DEBUG, sText);
			this->UpdateState();
			return;
		}
		//The document has no text after a zero, and one can be in it.
		for(uint uByte = 0; uByte < uBytes; uByte++)
		{
			sText[uByte] = sText[uByte] ? sText[uByte] : ' ';
		}
		sText[uBytes] = '\0';
		this->Output.Append(OUTPUT_DEBUG, sText);
	}
}

bool MainForm::StopApplication(bool bAsk)
{
	if(!this->IsRunning())
	{
		return true;
	}
	//After debugging, only the form of its console is still there.
	const bool bFinished = this->bDebugged && this->uConsoleId && this->Target.State() == DEBUG_NONE;
	if(bAsk && !bFinished && MessageBox::Show(this, (this->RunningName + " is still running.\n\nStop it?").Text(), TOS_APP_NAME, MB_YESNO,
		ICON_QUESTION) != DIALOG_YES)
	{
		return false;
	}
	this->StopDebugger();
	if(this->pApplication)
	{
		delete this->pApplication; //Ends it.
		this->pApplication = NULL;
		this->Output.Append(OUTPUT_DEBUG, (this->RunningName + " was stopped.\n").Text());
	}
	if(this->IsRunning())
	{
		(void)KillProcess(this->uConsoleId);
		(void)WaitProcess(this->uConsoleId, 1000, NULL);
		this->uConsoleId = 0;
	}
	this->UpdateState();
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MainForm::OnTimer(Component *pSender)
{
	if(this->pBuild)
	{
		this->ReadBuild();
	}
	if(this->pApplication)
	{
		this->ReadApplication();
	}
	this->PollDebugger();
	if(this->Search.IsRunning())
	{
		String Found;
		const bool bMore = this->Search.Step(SEARCH_TIME, &Found);
		if(!Found.IsEmpty())
		{
			this->Output.Append(OUTPUT_FIND, Found.Text());
		}
		if(!bMore)
		{
			char sText[96];
			snprintf(sText, sizeof(sText), "%u line(s) in %u file(s), %u file(s) were searched.\n", this->Search.Matches(), this->Search.MatchingFiles(),
				this->Search.SearchedFiles());
			this->Output.Append(OUTPUT_FIND, sText);
		}
	}
	const bool bConsole = this->uConsoleId != 0;
	if(bConsole && !this->IsRunning())
	{
		this->UpdateState();
	}
	if(!this->pBuild && !this->pApplication && !this->uConsoleId && !this->Search.IsRunning() && this->Target.State() == DEBUG_NONE)
	{
		this->Poll.Stop();
	}
}

void MainForm::OnBuildMenu(Component *pSender)
{
	this->UpdateState();
}

//Only this source, without the linker.
void MainForm::CompileFile(const String &Path)
{
	const Project *pProject = this->ProjectOf(Path);
	if(pProject)
	{
		(void)this->Build(pProject, String(" /compile ") + Quoted(Path), AFTER_NOTHING);
	}
}

void MainForm::OnCompile(Component *pSender)
{
	if(this->Current())
	{
		this->CompileFile(this->Current()->Path());
	}
}

void MainForm::OnCompileItem(Component *pSender)
{
	this->CompileFile(this->SelectedPath());
}

void MainForm::OnBuild(Component *pSender)
{
	(void)this->Build(NULL, String(), AFTER_NOTHING);
}

void MainForm::OnRebuild(Component *pSender)
{
	(void)this->Build(NULL, " /rebuild", AFTER_NOTHING);
}

void MainForm::OnClean(Component *pSender)
{
	(void)this->Build(NULL, " /clean", AFTER_NOTHING);
}

void MainForm::OnBuildProject(Component *pSender)
{
	if(this->CurrentProject())
	{
		(void)this->Build(this->CurrentProject(), String(), AFTER_NOTHING);
	}
}

void MainForm::OnRebuildProject(Component *pSender)
{
	if(this->CurrentProject())
	{
		(void)this->Build(this->CurrentProject(), " /rebuild", AFTER_NOTHING);
	}
}

void MainForm::OnCleanProject(Component *pSender)
{
	if(this->CurrentProject())
	{
		(void)this->Build(this->CurrentProject(), " /clean", AFTER_NOTHING);
	}
}

void MainForm::OnExecute(Component *pSender)
{
	(void)this->BuildStartup(AFTER_EXECUTE);
}

void MainForm::OnStop(Component *pSender)
{
	(void)this->StopApplication(false);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Errors.

void MainForm::MarkErrors(Document *pDocument)
{
	pDocument->Editor.ClearMarks(LINEMARK_ERROR | LINEMARK_WARNING);
	const List<ERRORENTRY> &Entries = this->Output.Errors.Entries();
	for(uint uEntry = 0; uEntry < Entries.Count() && !pDocument->Path().IsEmpty(); uEntry++)
	{
		const ERRORENTRY &Entry = Entries[uEntry];
		if(Entry.iLine > 0 && Entry.iLine <= pDocument->Editor.LineCount() && Entry.Path.IsSameName(pDocument->Path().Text()))
		{
			pDocument->Editor.SetMark(Entry.iLine - 1, pDocument->Editor.Mark(Entry.iLine - 1) | (Entry.bError ? LINEMARK_ERROR : LINEMARK_WARNING));
		}
	}
}

//Their marks in the lines go with them.
void MainForm::OnErrorsCleared(Component *pSender)
{
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->MarkErrors(this->Documents[uDocument]);
	}
}

void MainForm::GoToEntry(const ERRORENTRY *pEntry)
{
	if(pEntry)
	{
		this->ShowMessage(pEntry->Text.Text());
		if(pEntry->iLine > 0)
		{
			this->GoTo(pEntry->Path, pEntry->iLine, pEntry->iColumn);
		}
	}
}

void MainForm::OnErrorEntry(Component *pSender)
{
	this->GoToEntry(this->Output.Errors.SelectedEntry());
}

//In the Error List, or in the lines that were found while those are displayed.
bool MainForm::GoToError(int iStep)
{
	if(this->Output.Current() != OUTPUT_FIND)
	{
		const ERRORENTRY *pEntry = this->Output.Errors.Step(iStep);
		if(!pEntry)
		{
			this->ShowMessage("There are no errors.");
			return false;
		}
		this->Output.Show(OUTPUT_ERRORS);
		this->GoToEntry(pEntry);
		return true;
	}
	const int iCount = this->Output.LineCount(OUTPUT_FIND);
	int iLine = this->iErrorLine;
	for(int iLook = 0; iLook < iCount; iLook++)
	{
		iLine = (iLine < 0 && iStep < 0) ? iCount - 1 : (iLine + iStep + iCount) % iCount;
		OUTPUTPLACE Place;
		if(OutputPane::FindPlace(this->Output.Line(OUTPUT_FIND, iLine), &Place))
		{
			this->iErrorLine = iLine;
			this->Output.SelectLine(OUTPUT_FIND, iLine);
			this->ShowMessage(this->Output.Line(OUTPUT_FIND, iLine).Text());
			this->GoTo(Place.Path, Place.iLine, Place.iColumn);
			return true;
		}
	}
	this->ShowMessage("There are no more places.");
	return false;
}

void MainForm::OnNextError(Component *pSender)
{
	(void)this->GoToError(1);
}

void MainForm::OnPreviousError(Component *pSender)
{
	(void)this->GoToError(-1);
}

void MainForm::OnOutputLine(Component *pSender)
{
	const OUTPUTTAB eTab = this->Output.Current();
	const int iLine = this->Output.View(eTab)->CursorLine();
	OUTPUTPLACE Place;
	if(OutputPane::FindPlace(this->Output.Line(eTab, iLine), &Place))
	{
		this->iErrorLine = (eTab == OUTPUT_FIND) ? iLine : this->iErrorLine;
		this->Output.SelectLine(eTab, iLine);
		this->GoTo(Place.Path, Place.iLine, Place.iColumn);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
