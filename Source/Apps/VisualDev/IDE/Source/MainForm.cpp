////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORM_CPP_
#define _VISUALDEV_MAINFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: the controls and menus.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "MainForm.h"
#include "TOSVersion.H"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MIN_PANE_WIDTH		100
#define MIN_CODE_WIDTH		200
#define MIN_CODE_HEIGHT		60
#define MIN_OUTPUT_HEIGHT	60
#define MIN_VALUE_WIDTH		160

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

MainForm::MainForm(void)
{
	this->uUntitled = 0;
	this->FindWhat.uFlags = 0;
	this->FindWhat.bSystem = false;
	this->bMadeShown = false;
	this->bBusy = false;
	this->pBuild = NULL;
	this->eAfterBuild = AFTER_NOTHING;
	this->pApplication = NULL;
	this->uConsoleId = 0;
	this->bDebugged = false;
	this->bValues = false;
	this->iValueWidth = 400;
	this->iErrorLine = -1;
	this->iPaneWidth = 190;
	this->iOutputHeight = 150;
	this->bPane = true;
	this->bOutput = true;
	this->bLineNumbers = true;
	this->Completion.SetProject(&this->Work);
	this->Completion.PlacesFound.Add(this, &MainForm::OnPlacesFound);
	this->Completion.Impossible.Add(this, &MainForm::OnNoCompletion);
	this->LoadSettings();
	this->ReadRecent();
	this->RecentProjectsItem->AddSubMenu()->Opening.Add(this, &MainForm::OnRecentMenu);
	this->CodeItems.Add(this->FindItem);
	this->CodeItems.Add(this->FindNextItem);
	this->CodeItems.Add(this->ReplaceItem);
	this->CodeItems.Add(this->GoToLineItem);
	this->CodeItems.Add(this->DefinitionItem);
	this->CodeItems.Add(this->DeclarationItem);
	this->CodeItems.Add(this->BraceItem);
	this->CodeItems.Add(this->CompleteItem);
	this->CodeItems.Add(this->ParametersItem);
	this->CodeItems.Add(this->BookmarkItem);
	this->CodeItems.Add(this->NextBookmarkItem);
	this->CodeItems.Add(this->PreviousBookmarkItem);
	this->CodeItems.Add(this->ClearBookmarksItem);
	this->CodeItems.Add(this->CutLineItem);
	this->CodeItems.Add(this->DeleteLineItem);
	this->CodeItems.Add(this->LowerCaseItem);
	this->CodeItems.Add(this->UpperCaseItem);
	this->CodeItems.Add(this->OpenHeaderItem);
	this->ProjectItems.Add(this->NewFileItem);
	this->ProjectItems.Add(this->NewFormItem);
	this->ProjectItems.Add(this->AddFileItem);
	this->ProjectItems.Add(this->NewFolderItem);
	this->ProjectItems.Add(this->ResourcesItem);
	this->ProjectItems.Add(this->SettingsItem);
	this->BuildItems.Add(this->BuildItem);
	this->BuildItems.Add(this->RebuildItem);
	this->BuildItems.Add(this->CleanItem);
	this->BuildItems.Add(this->ExecuteItem);
	this->StepItems.Add(this->StepIntoItem);
	this->StepItems.Add(this->StepOverItem);
	this->StoppedItems.Add(this->StepOutItem);
	this->StepItems.Add(this->RunToCursorItem);
	this->StoppedItems.Add(this->ShowPlaceItem);
	this->StoppedItems.Add(this->QuickWatchItem);
	this->CodeItems.Add(this->BreakpointItem);
	this->FilesItem->AddSubMenu()->Opening.Add(this, &MainForm::OnDocumentsMenu);
	this->StepItems.Add(this->RunToItem);
	this->StoppedItems.Add(this->WatchItem);
	this->Pane.NodeActivated.Add(this, &MainForm::OnItemActivated);
	this->Output.LineActivated.Add(this, &MainForm::OnOutputLine);
	this->Values.SetTarget(&this->Target);
	this->Values.FrameChosen.Add(this, &MainForm::OnFrameChosen);
	this->PlaceControls();
	this->UpdateState();
}

MainForm::~MainForm(void)
{
	delete this->pBuild;
	delete this->pApplication;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		delete this->Documents[uDocument];
	}
}

void MainForm::Start(const char *sFile)
{
	if(sFile[0])
	{
		char sPath[APPLICATION_MAX_PATH];
		if(!FullPath(sFile, sPath))
		{
			return;
		}
		const char *sExtension = PROJECT_EXTENSION;
		const uint uLength = strlen(sPath);
		if(uLength > strlen(sExtension) && strcmpi(sPath + uLength - strlen(sExtension), sExtension) == 0)
		{
			(void)this->OpenProject(sPath);
		}
		else{
			(void)this->OpenDocument(sPath);
		}
		return;
	}
	SYSFILEINFO Info;
	if(this->Recent.Count() && FileSystem::GetFileInfo(this->Recent[0].Text(), &Info))
	{
		(void)this->OpenProject(this->Recent[0]);
	}
}

void MainForm::LoadSettings(void)
{
	AppSettings Saved(TOS_APP_ID);
	this->iPaneWidth = Saved.Get("pane_width", this->iPaneWidth);
	this->iOutputHeight = Saved.Get("output_height", this->iOutputHeight);
	this->iValueWidth = Saved.Get("value_width", this->iValueWidth);
	this->bPane = Saved.Get("pane", 1) != 0;
	this->bOutput = Saved.Get("output", 1) != 0;
	this->bLineNumbers = Saved.Get("line_numbers", 1) != 0;
	this->Completion.SetAutomatic(Saved.Get("completion", 1) != 0);
	this->Completion.SetChecking(Saved.Get("checking", 1) != 0);
	this->Completion.SetDescribing(Saved.Get("describing", 1) != 0);
}

void MainForm::SaveSettings(void)
{
	AppSettings Saved(TOS_APP_ID);
	Saved.Set("pane_width", this->iPaneWidth);
	Saved.Set("output_height", this->iOutputHeight);
	Saved.Set("value_width", this->iValueWidth);
	Saved.Set("pane", this->bPane);
	Saved.Set("output", this->bOutput);
	Saved.Set("line_numbers", this->bLineNumbers);
	Saved.Set("completion", this->Completion.Automatic());
	Saved.Set("checking", this->Completion.Checking());
	Saved.Set("describing", this->Completion.Describing());
	(void)Saved.Save(); //On a CD it is not possible.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The menus and the toolbar.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//A number between two others. The smaller one if there is no room.
static int Between(int iValue, int iMinimum, int iMaximum)
{
	iValue = (iValue > iMaximum) ? iMaximum : iValue;
	return (iValue < iMinimum) ? iMinimum : iValue;
}

void MainForm::PlaceControls(void)
{
	const Rect rContent = this->ContentRect();
	this->Tools.SetBounds(rContent.iX, rContent.iY, rContent.iWidth, TOOLBAR_DEFAULT_HEIGHT);
	const int iTop = rContent.iY + TOOLBAR_DEFAULT_HEIGHT;
	const int iHeight = rContent.Bottom() - iTop;
	const int iMaxPane = rContent.iWidth - MIN_CODE_WIDTH - SPLITTER_SIZE;
	const int iPane = this->bPane ? Between(this->iPaneWidth, MIN_PANE_WIDTH, iMaxPane) : 0;
	const int iLeft = rContent.iX + iPane + (this->bPane ? SPLITTER_SIZE : 0);
	const int iWidth = rContent.Right() - iLeft;
	const int iMaxOutput = iHeight - MIN_CODE_HEIGHT - TABSTRIP_HEIGHT - SPLITTER_SIZE;
	const bool bBottom = this->bOutput || this->bValues;
	const int iOutput = bBottom ? Between(this->iOutputHeight, MIN_OUTPUT_HEIGHT, iMaxOutput) : 0;
	const int iEnd = rContent.Bottom() - iOutput - (bBottom ? SPLITTER_SIZE : 0);
	const int iValues = !this->bValues ? 0 : !this->bOutput ? iWidth : Between(this->iValueWidth, MIN_VALUE_WIDTH, iWidth - MIN_VALUE_WIDTH - SPLITTER_SIZE);

	this->Pane.SetVisible(this->bPane);
	this->Bar.SetVisible(this->bPane);
	this->Output.SetVisible(this->bOutput);
	this->OutputBar.SetVisible(bBottom);
	this->Values.SetVisible(this->bValues);
	this->ValueBar.SetVisible(this->bValues && this->bOutput);
	if(this->bPane)
	{
		this->Pane.SetBounds(rContent.iX, iTop, iPane, iHeight);
		this->Bar.SetLimits(MIN_PANE_WIDTH, iMaxPane);
		this->Bar.SetBounds(rContent.iX + iPane, iTop, SPLITTER_SIZE, iHeight);
	}
	if(bBottom)
	{
		this->OutputBar.SetLimits(iTop + TABSTRIP_HEIGHT + MIN_CODE_HEIGHT, rContent.Bottom() - MIN_OUTPUT_HEIGHT - SPLITTER_SIZE);
		this->OutputBar.SetBounds(iLeft, iEnd, iWidth, SPLITTER_SIZE);
		this->Output.SetBounds(iLeft, iEnd + SPLITTER_SIZE, iWidth - iValues - (this->bValues ? SPLITTER_SIZE : 0), iOutput);
		this->ValueBar.SetLimits(iLeft + MIN_VALUE_WIDTH, rContent.Right() - MIN_VALUE_WIDTH - SPLITTER_SIZE);
		this->ValueBar.SetBounds(rContent.Right() - iValues - SPLITTER_SIZE, iEnd + SPLITTER_SIZE, SPLITTER_SIZE, iOutput);
		this->Values.SetBounds(rContent.Right() - iValues, iEnd + SPLITTER_SIZE, iValues, iOutput);
	}
	this->Tabs.SetBounds(iLeft, iTop, iWidth, TABSTRIP_HEIGHT);
	this->Empty.SetBounds(iLeft, iTop + TABSTRIP_HEIGHT, iWidth, iEnd - iTop - TABSTRIP_HEIGHT);
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->Documents[uDocument]->SetArea(this->Empty.Width(), this->Empty.Height());
	}
}

void MainForm::OnResize(void)
{
	Form::OnResize();
	this->PlaceControls();
}

bool MainForm::OnKeyDown(const KEYPRESS *pKey)
{
	return this->MoreKeys.HandleShortcut(pKey) || Form::OnKeyDown(pKey);
}

void MainForm::OnBar(Component *pSender)
{
	this->iPaneWidth = this->Bar.Position() - this->ContentRect().iX;
	this->PlaceControls();
}

void MainForm::OnOutputBar(Component *pSender)
{
	this->iOutputHeight = this->ContentRect().Bottom() - this->OutputBar.Position() - SPLITTER_SIZE;
	this->PlaceControls();
}

void MainForm::OnValueBar(Component *pSender)
{
	this->iValueWidth = this->ContentRect().Right() - this->ValueBar.Position() - SPLITTER_SIZE;
	this->PlaceControls();
}

void MainForm::OnHint(Component *pSender)
{
	this->ShowMessage(this->Tools.Hint());
}

void MainForm::ShowMessage(const char *sText)
{
	this->Status.SetText(sText);
}

void MainForm::ShowError(const String &Text)
{
	MessageBox::Show(this, Text.Text(), TOS_APP_NAME, MB_OK, ICON_ERROR);
}

//What is possible now, and the title.
void MainForm::UpdateState(void)
{
	Document *pDocument = this->Current();
	const bool bText = pDocument && !pDocument->IsDesigned();
	const bool bProject = this->Work.IsOpen();
	const bool bIdle = bProject && !this->pBuild;
	bool bAnyModified = false;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		bAnyModified = bAnyModified || this->Documents[uDocument]->IsModified();
	}

	String Title;
	if(bProject)
	{
		Title = this->Work.Name + " - ";
	}
	Title += TOS_APP_NAME;
	if(pDocument)
	{
		Title += String(" - [") + (pDocument->Path().IsEmpty() ? pDocument->Name() : pDocument->Path()) + "]";
	}
	if(!Title.Is(this->Text()))
	{
		this->SetText(Title.Text());
	}

	this->SaveItem->SetEnabled(pDocument != NULL);
	this->DesignItem->SetEnabled(pDocument && FormFile::IsFormFile(pDocument->Path()));
	this->DesignItem->SetText(bText ? "&Designer" : "Form as te&xt");
	this->SaveAsItem->SetEnabled(pDocument != NULL);
	this->SaveAllItem->SetEnabled(bAnyModified);
	this->CloseItem->SetEnabled(pDocument != NULL);
	this->CloseProjectItem->SetEnabled(bIdle);
	for(uint uItem = 0; uItem < this->CodeItems.Count(); uItem++)
	{
		this->CodeItems[uItem]->SetEnabled(bText);
	}
	for(uint uItem = 0; uItem < this->ProjectItems.Count(); uItem++)
	{
		this->ProjectItems[uItem]->SetEnabled(bProject);
	}
	for(uint uItem = 0; uItem < this->BuildItems.Count(); uItem++)
	{
		this->BuildItems[uItem]->SetEnabled(bIdle);
	}
	const bool bCompile = bIdle && pDocument && Project::IsCompiled(Project::KindOf(pDocument->Path()))
		&& this->Work.FindFile(this->Work.RelativePath(pDocument->Path()));
	this->CompileItem->SetEnabled(bCompile);
	this->StopBuildItem->SetEnabled(this->pBuild != NULL);
	this->StopItem->SetEnabled(this->IsRunning());
	const DEBUGSTATE eState = this->Target.State();
	const bool bStopped = eState == DEBUG_STOPPED;
	const bool bCanGo = bIdle && (eState == DEBUG_NONE || bStopped);
	this->GoItem->SetText(bStopped ? "&Continue" : "&Go");
	this->GoItem->SetEnabled(bCanGo);
	this->RestartItem->SetEnabled(bIdle && eState != DEBUG_NONE);
	this->BreakItem->SetEnabled(eState == DEBUG_RUNNING);
	//A key is only for one item.
	this->StopBuildItem->SetShortcut(this->pBuild ? KEY_BREAK : 0, this->pBuild ? KEYMOD_CTRL : 0);
	this->BreakItem->SetShortcut(this->pBuild ? 0 : KEY_BREAK, this->pBuild ? 0 : KEYMOD_CTRL);
	for(uint uItem = 0; uItem < this->StepItems.Count(); uItem++)
	{
		this->StepItems[uItem]->SetEnabled(bCanGo);
	}
	for(uint uItem = 0; uItem < this->StoppedItems.Count(); uItem++)
	{
		this->StoppedItems[uItem]->SetEnabled(bStopped);
	}

	this->SaveButton->SetEnabled(pDocument && pDocument->IsModified());
	this->SaveAllButton->SetEnabled(bAnyModified);
	this->UndoButton->SetEnabled(pDocument && pDocument->Editor.CanUndo());
	this->RedoButton->SetEnabled(pDocument && pDocument->Editor.CanRedo());
	this->FindButton->SetEnabled(bText);
	this->CompileButton->SetEnabled(bCompile);
	this->BuildButton->SetEnabled(bIdle);
	this->StopBuildButton->SetEnabled(this->pBuild != NULL);
	this->ExecuteButton->SetEnabled(bIdle);
	this->GoButton->SetEnabled(bCanGo);
	this->BreakButton->SetEnabled(eState == DEBUG_RUNNING);
	this->StepIntoButton->SetEnabled(bCanGo);
	this->StepOverButton->SetEnabled(bCanGo);
	this->StepOutButton->SetEnabled(bStopped);
	this->QuickWatchButton->SetEnabled(bStopped);
	this->BreakpointButton->SetEnabled(bText);
	this->StopButton->SetEnabled(this->IsRunning());
	this->SettingsButton->SetEnabled(bProject);
	this->BackItem->SetEnabled(this->History.CanGoBack());
	this->ForwardItem->SetEnabled(this->History.CanGoForward());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void MainForm::OnViewMenu(Component *pSender)
{
	this->PaneItem->SetChecked(this->bPane);
	this->OutputItem->SetChecked(this->bOutput);
	this->NumbersItem->SetChecked(this->bLineNumbers);
	this->AutomaticItem->SetChecked(this->Completion.Automatic());
	this->CheckingItem->SetChecked(this->Completion.Checking());
	this->DescribingItem->SetChecked(this->Completion.Describing());
}

//Displays it and goes there, or hides it when it has the focus already.
void MainForm::OnShowProject(Component *pSender)
{
	this->bPane = !(this->bPane && this->Pane.Focused());
	this->PlaceControls();
	if(this->bPane)
	{
		(void)this->Pane.Focus();
	}
	else if(this->Current())
	{
		this->Current()->Focus();
	}
}

void MainForm::OnShowOutput(Component *pSender)
{
	OutputView *pView = this->Output.View(this->Output.Current());
	this->bOutput = !(this->bOutput && pView->Focused());
	this->PlaceControls();
	if(this->bOutput)
	{
		(void)pView->Focus();
	}
	else if(this->Current())
	{
		this->Current()->Focus();
	}
}

void MainForm::OnLineNumbers(Component *pSender)
{
	this->bLineNumbers = !this->bLineNumbers;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->Documents[uDocument]->Editor.SetLineNumbers(this->bLineNumbers);
	}
}

void MainForm::OnAutomatic(Component *pSender)
{
	this->Completion.SetAutomatic(!this->Completion.Automatic());
}

void MainForm::OnChecking(Component *pSender)
{
	this->Completion.SetChecking(!this->Completion.Checking());
}

void MainForm::OnDescribing(Component *pSender)
{
	this->Completion.SetDescribing(!this->Completion.Describing());
}

//While typing, so no message box. Without it, nobody knows why there is no list.
void MainForm::OnNoCompletion(Component *pSender)
{
	String Why("Names can not be completed: clangd could not be started.");
	(void)this->Completion.CanAsk(&Why);
	this->ShowMessage(Why.Text());
}

void MainForm::OnActivated(Component *pSender)
{
	this->CheckDisk();
	this->Completion.Recheck();
}

void MainForm::OnExit(Component *pSender)
{
	this->Close();
}

bool MainForm::OnClosing(void)
{
	if(this->Work.IsOpen() ? !this->CloseProject() : !this->CloseAll())
	{
		return false;
	}
	this->SaveSettings();
	return Form::OnClosing();
}

void MainForm::OnKeyHelp(Component *pSender)
{
	MessageBox::Show(this,
		"F7:  Build\n"
		"Ctrl+F7:  Compile this file\n"
		"Ctrl+Break:  Stop build\n"
		"F4, Shift+F4:  Next and previous error\n"
		"Ctrl+F5:  Execute, without the debugger\n"
		"Alt+F7:  Project settings\n"
		"\n"
		"F5:  Go, or continue\n"
		"Shift+F5, Ctrl+Shift+F5:  Stop, restart\n"
		"F9:  Toggle breakpoint\n"
		"F10, F11, Shift+F11:  Step over, into, out\n"
		"Ctrl+F10:  Run to cursor\n"
		"Ctrl+Break:  Break\n"
		"Shift+F9:  QuickWatch\n"
		"\n"
		"Ctrl+Tab, Ctrl+F6:  Next file\n"
		"Ctrl+F4:  Close file\n"
		"Alt+0, Alt+2:  Workspace, output\n"
		"Shift+F7:  A form in the designer, or as text\n"
		"\n"
		"Ctrl+F, F3, Shift+F3:  Find, next, previous\n"
		"Ctrl+F3:  Find the word at the cursor\n"
		"Ctrl+H:  Replace\n"
		"Ctrl+G:  Go to line\n"
		"F12, Ctrl+F12:  Go to definition, declaration\n"
		"Ctrl+-, Ctrl+Shift+-:  Go back, forward\n"
		"Ctrl+]:  Matching brace\n"
		"Ctrl+Space:  Complete the word\n"
		"Ctrl+Shift+Space:  Display the parameters of a call\n"
		"Ctrl+F2, F2, Shift+F2:  Bookmark, next, previous\n"
		"Ctrl+Shift+G:  Open the header of this #include\n"
		"Ctrl+L, Ctrl+Shift+L:  Cut line, delete line\n"
		"Ctrl+U, Ctrl+Shift+U:  Lower case, upper case", "Keys", MB_OK, ICON_NONE);
}

void MainForm::OnAbout(Component *pSender)
{
	MessageBox::Show(this, TOS_APP_NAME " v" TOS_APP_VERSION " by " TOS_APP_COMPANY "\n\n" TOS_APP_DESCRIPTION, "About " TOS_APP_NAME, MB_OK,
		ICON_INFORMATION);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
