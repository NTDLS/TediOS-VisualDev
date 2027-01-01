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
#include "OptionsForm.h"
#include "Resources.h"
#include "AppId.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MIN_PANE_WIDTH		100
#define PANE_TITLE_HEIGHT	24
#define PANE_TOOLS_HEIGHT	24
#define PANE_SEARCH_HEIGHT	24
#define PANE_TOGGLE_WIDTH	30		//Also of the collapsed pane.
#define CONFIGURATION_WIDTH	110
#define STARTUP_WIDTH		170
#define LIST_SPACE			4		//Around the lists in the toolbar.
#define KEY_OF_SEMICOLON	39		//Not one of the KEY_* that a menu can have.
#define MIN_CODE_WIDTH		200
#define MIN_CODE_HEIGHT		60
#define MIN_OUTPUT_HEIGHT	60
#define MIN_VALUE_WIDTH		160

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

MainForm::MainForm(void)
{
	this->uUntitled = 0;
	this->bFilling = false;
	this->bSecondKey = false;
	this->uDiskChanges = 0;
	this->uSolutionTime = 0;
	this->FindWhat.uFlags = 0;
	this->FindWhat.bSystem = false;
	this->FindWhat.eScope = FINDSCOPE_SOLUTION;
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
	this->iPaneWidth = 240;
	this->FilesDropped.Add(this, &MainForm::OnFilesDropped);
	this->iOutputHeight = 150;
	this->bPane = true;
	this->bOutput = true;
	this->bOpenedToDebug = false;
	this->Completion.SetSolution(&this->Work);
	this->Pane.SetSolution(&this->Work);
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
	this->CodeItems.Add(this->DuplicateItem);
	this->CodeItems.Add(this->MoveUpItem);
	this->CodeItems.Add(this->MoveDownItem);
	this->CodeItems.Add(this->CommentItem);
	this->CodeItems.Add(this->UncommentItem);
	this->CodeItems.Add(this->LowerCaseItem);
	this->CodeItems.Add(this->UpperCaseItem);
	this->CodeItems.Add(this->OpenHeaderItem);
	this->ProjectItems.Add(this->NewFileItem);
	this->ProjectItems.Add(this->NewFormItem);
	this->ProjectItems.Add(this->AddFileItem);
	this->ProjectItems.Add(this->NewFolderItem);
	this->ProjectItems.Add(this->ResourcesItem);
	this->ProjectItems.Add(this->SettingsItem);
	this->ProjectItems.Add(this->StartupItem);
	this->SolutionItems.Add(this->AddNewProjectItem);
	this->SolutionItems.Add(this->AddProjectItem);
	this->SolutionItems.Add(this->RefreshItem);
	this->BuildItems.Add(this->BuildItem);
	this->BuildItems.Add(this->RebuildItem);
	this->BuildItems.Add(this->CleanItem);
	this->BuildProjectItems.Add(this->BuildProjectItem);
	this->BuildProjectItems.Add(this->RebuildProjectItem);
	this->BuildProjectItems.Add(this->CleanProjectItem);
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
	this->Pane.RenameKey.Add(this, &MainForm::OnRenameItem);
	this->Pane.DeleteKey.Add(this, &MainForm::OnDeleteItem);
	this->Output.Errors.EntryActivated.Add(this, &MainForm::OnErrorEntry);
	this->Output.LineActivated.Add(this, &MainForm::OnOutputLine);
	this->Output.TabClicked.Add(this, &MainForm::OnOutputTabClicked);
	this->Output.ErrorsCleared.Add(this, &MainForm::OnErrorsCleared);
	this->Values.SetTarget(&this->Target);
	this->Values.FrameChosen.Add(this, &MainForm::OnFrameChosen);
	this->Tip.ValueChanged.Add(this, &MainForm::OnTipValue);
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
		if(Solution::IsSolutionFile(sPath))
		{
			(void)this->OpenSolution(sPath);
		}
		else{
			(void)this->OpenDocument(sPath);
		}
		return;
	}
	SYSFILEINFO Info;
	if(this->Chosen.bOpenLast && this->Recent.Count() && FileSystem::GetFileInfo(this->Recent[0].Text(), &Info))
	{
		(void)this->OpenSolution(this->Recent[0]);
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
	this->Chosen.Load(Saved);
	this->UseOptions();
}

void MainForm::SaveSettings(void)
{
	AppSettings Saved(TOS_APP_ID);
	Saved.Set("pane_width", this->iPaneWidth);
	Saved.Set("output_height", this->iOutputHeight);
	Saved.Set("value_width", this->iValueWidth);
	Saved.Set("pane", this->bPane);
	Saved.Set("output", this->bOutput && !this->bOpenedToDebug);
	this->Chosen.Save(&Saved);
	(void)Saved.Save(); //On a CD it is not possible.
}

void MainForm::UseOptions(void)
{
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->Documents[uDocument]->SetOptions(&this->Chosen);
	}
	this->Output.SetTextFont(this->Chosen.bOutputFont ? this->Chosen.CodeFont() : NULL);
	this->Completion.SetAutomatic(this->Chosen.bAutomatic);
	this->Completion.SetChecking(this->Chosen.bChecking);
	this->Completion.SetDescribing(this->Chosen.bDescribing);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The places of the controls.

//A number between two others. The smaller one if there is no room.
static int Between(int iValue, int iMinimum, int iMaximum)
{
	iValue = (iValue > iMaximum) ? iMaximum : iValue;
	return (iValue < iMinimum) ? iMinimum : iValue;
}

//Up to the end of its last button.
static int WidthOf(ToolBar *pBar)
{
	int iWidth = 0;
	for(int iPart = 0; pBar->PartArea(iPart).iWidth > 0; iPart++)
	{
		iWidth = pBar->PartArea(iPart).Right();
	}
	return iWidth;
}

void MainForm::PlaceControls(void)
{
	const Rect rContent = this->ContentRect();
	int iX = rContent.iX + WidthOf(&this->Tools) + LIST_SPACE;
	const int iListHeight = TOOLBAR_DEFAULT_HEIGHT - 2 * LIST_SPACE;
	this->Tools.SetBounds(rContent.iX, rContent.iY, iX - rContent.iX, TOOLBAR_DEFAULT_HEIGHT);
	this->ConfigurationBox.SetBounds(iX, rContent.iY + LIST_SPACE, CONFIGURATION_WIDTH, iListHeight);
	iX += CONFIGURATION_WIDTH + LIST_SPACE;
	this->StartupBox.SetBounds(iX, rContent.iY + LIST_SPACE, STARTUP_WIDTH, iListHeight);
	iX += STARTUP_WIDTH + LIST_SPACE;
	this->RunTools.SetBounds(iX, rContent.iY, (rContent.Right() > iX) ? rContent.Right() - iX : 0, TOOLBAR_DEFAULT_HEIGHT);
	const int iTop = rContent.iY + TOOLBAR_DEFAULT_HEIGHT;
	const int iHeight = rContent.Bottom() - iTop;
	const int iMaxPane = rContent.iWidth - MIN_CODE_WIDTH - SPLITTER_SIZE;
	const int iPane = this->bPane ? Between(this->iPaneWidth, MIN_PANE_WIDTH, iMaxPane) : 0;
	const int iLeft = rContent.iX + (this->bPane ? iPane + SPLITTER_SIZE : PANE_TOGGLE_WIDTH);
	const int iWidth = rContent.Right() - iLeft;
	const int iMaxOutput = iHeight - MIN_CODE_HEIGHT - TABSTRIP_HEIGHT - SPLITTER_SIZE;
	const int iOutput = this->bOutput ? Between(this->iOutputHeight, MIN_OUTPUT_HEIGHT, iMaxOutput) : TABSTRIP_HEIGHT;
	const int iEnd = rContent.Bottom() - iOutput - (this->bOutput ? SPLITTER_SIZE : 0);
	const int iBelow = iEnd + (this->bOutput ? SPLITTER_SIZE : 0);
	const bool bShowValues = this->bValues && this->bOutput;
	const int iValues = bShowValues ? Between(this->iValueWidth, MIN_VALUE_WIDTH, iWidth - MIN_VALUE_WIDTH - SPLITTER_SIZE) : 0;

	this->PaneTitle.SetVisible(this->bPane);
	this->PaneTools.SetVisible(this->bPane);
	this->SearchBox.SetVisible(this->bPane);
	this->Pane.SetVisible(this->bPane);
	this->Bar.SetVisible(this->bPane);
	this->OutputBar.SetVisible(this->bOutput);
	this->Values.SetVisible(bShowValues);
	this->ValueBar.SetVisible(bShowValues);
	this->PaneCollapseButton->SetVisible(this->bPane);
	this->PaneExpandButton->SetVisible(!this->bPane);
	this->BottomCollapseButton->SetVisible(this->bOutput);
	this->BottomExpandButton->SetVisible(!this->bOutput);
	this->PaneToggle.SetBounds(this->bPane ? rContent.iX + iPane - PANE_TOGGLE_WIDTH : rContent.iX, iTop, PANE_TOGGLE_WIDTH, PANE_TITLE_HEIGHT);
	if(this->bPane)
	{
		const int iTree = PANE_TITLE_HEIGHT + PANE_TOOLS_HEIGHT + PANE_SEARCH_HEIGHT;
		this->PaneTitle.SetBounds(rContent.iX + LIST_SPACE, iTop + LIST_SPACE, iPane - LIST_SPACE - PANE_TOGGLE_WIDTH, PANE_TITLE_HEIGHT - LIST_SPACE);
		this->PaneTools.SetBounds(rContent.iX, iTop + PANE_TITLE_HEIGHT, iPane, PANE_TOOLS_HEIGHT);
		this->SearchBox.SetBounds(rContent.iX, iTop + PANE_TITLE_HEIGHT + PANE_TOOLS_HEIGHT, iPane, PANE_SEARCH_HEIGHT);
		this->Pane.SetBounds(rContent.iX, iTop + iTree, iPane, iHeight - iTree);
		this->Bar.SetLimits(MIN_PANE_WIDTH, iMaxPane);
		this->Bar.SetBounds(rContent.iX + iPane, iTop, SPLITTER_SIZE, iHeight);
	}
	const int iOutputWidth = iWidth - iValues - (bShowValues ? SPLITTER_SIZE : 0);
	if(this->bOutput)
	{
		this->OutputBar.SetLimits(iTop + TABSTRIP_HEIGHT + MIN_CODE_HEIGHT, rContent.Bottom() - MIN_OUTPUT_HEIGHT - SPLITTER_SIZE);
		this->OutputBar.SetBounds(iLeft, iEnd, iWidth, SPLITTER_SIZE);
	}
	this->Output.SetBounds(iLeft, iBelow, iOutputWidth, iOutput);
	this->OutputToggle.SetBounds(iLeft + iOutputWidth - OUTPUT_TOGGLE_WIDTH, iBelow, OUTPUT_TOGGLE_WIDTH, TABSTRIP_HEIGHT);
	if(bShowValues)
	{
		this->ValueBar.SetLimits(iLeft + MIN_VALUE_WIDTH, rContent.Right() - MIN_VALUE_WIDTH - SPLITTER_SIZE);
		this->ValueBar.SetBounds(rContent.Right() - iValues - SPLITTER_SIZE, iBelow, SPLITTER_SIZE, iOutput);
		this->Values.SetBounds(rContent.Right() - iValues, iBelow, iValues, iOutput);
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
	if(pKey->uKey == KEY_ESCAPE && this->SearchBox.Focused() && this->SearchBox.Text()[0])
	{
		this->SearchBox.SetText("");
		return true;
	}
	if((pKey->uKey == KEY_ARROWDOWN || pKey->uKey == KEY_RETURN) && this->SearchBox.Focused())
	{
		(void)this->Pane.SelectFirstMatch();
		(void)this->Pane.Focus();
		return true;
	}
	return this->MoreKeys.HandleShortcut(pKey) || Form::OnKeyDown(pKey);
}

bool MainForm::OnPreviewKey(const KEYPRESS *pKey)
{
	if(this->bSecondKey)
	{
		this->bSecondKey = false;
		this->SecondKey(pKey);
		return true;
	}
	if((pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT | KEYMOD_SHIFT)) != KEYMOD_CTRL)
	{
		return Form::OnPreviewKey(pKey);
	}
	if(pKey->uKey == KEY_K && this->Current() && !this->Current()->IsDesigned())
	{
		this->bSecondKey = true;
		this->ShowMessage("Ctrl+K was pressed. C comments lines, U uncomments them, K toggles a bookmark, N and P go to the next and previous one.");
		return true;
	}
	if(pKey->uKey == KEY_OF_SEMICOLON)
	{
		this->OnSearchKey(this);
		return true;
	}
	return Form::OnPreviewKey(pKey);
}

//With or without Ctrl.
void MainForm::SecondKey(const KEYPRESS *pKey)
{
	this->ShowMessage("");
	switch(pKey->uKey)
	{
		case KEY_C:
			this->CommentLines(true);
			break;
		case KEY_U:
			this->CommentLines(false);
			break;
		case KEY_K:
			this->OnBookmark(this);
			break;
		case KEY_N:
			this->OnNextBookmark(this);
			break;
		case KEY_P:
			this->OnPreviousBookmark(this);
			break;
		case KEY_L:
			this->OnClearBookmarks(this);
			break;
		default:
			this->ShowMessage("Ctrl+K with this key does nothing.");
			break;
	}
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

void MainForm::OnRunHint(Component *pSender)
{
	this->ShowMessage(this->RunTools.Hint());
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
	const bool bSolution = this->Work.IsOpen();
	const bool bIdle = bSolution && !this->pBuild;
	const bool bProject = this->CurrentProject() != NULL;
	const bool bCanRun = bIdle && this->Work.Startup() && this->Work.IsAvailable(this->Work.StartupIndex());
	bool bAnyModified = false;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		bAnyModified = bAnyModified || this->Documents[uDocument]->IsModified();
	}

	String Title;
	if(bSolution)
	{
		Title = this->Work.Name() + " - ";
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
	for(uint uItem = 0; uItem < this->SolutionItems.Count(); uItem++)
	{
		this->SolutionItems[uItem]->SetEnabled(bSolution);
	}
	for(uint uItem = 0; uItem < this->BuildItems.Count(); uItem++)
	{
		this->BuildItems[uItem]->SetEnabled(bIdle);
	}
	for(uint uItem = 0; uItem < this->BuildProjectItems.Count(); uItem++)
	{
		this->BuildProjectItems[uItem]->SetEnabled(bIdle && bProject);
	}
	this->ExecuteItem->SetEnabled(bCanRun);
	this->ConfigurationBox.SetEnabled(bIdle);
	this->StartupBox.SetEnabled(bIdle && this->Work.Count());
	const Project *pOwner = pDocument ? this->ProjectOf(pDocument->Path()) : NULL;
	const bool bCompile = bIdle && pOwner && pOwner->IsCompiled(pOwner->RelativePath(pDocument->Path()));
	this->CompileItem->SetEnabled(bCompile);
	this->StopBuildItem->SetEnabled(this->pBuild != NULL);
	this->StopItem->SetEnabled(this->IsRunning());
	const DEBUGSTATE eState = this->Target.State();
	const bool bStopped = eState == DEBUG_STOPPED;
	const bool bCanGo = bCanRun && (eState == DEBUG_NONE || bStopped);
	this->GoItem->SetText(bStopped ? "&Continue" : "&Start debugging");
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
	this->SyncButton->SetEnabled(pDocument && this->ProjectOf(pDocument->Path()));
	this->SaveAllButton->SetEnabled(bAnyModified);
	this->UndoButton->SetEnabled(pDocument && pDocument->Editor.CanUndo());
	this->RedoButton->SetEnabled(pDocument && pDocument->Editor.CanRedo());
	this->FindButton->SetEnabled(bText);
	this->CompileButton->SetEnabled(bCompile);
	this->BuildButton->SetEnabled(bIdle);
	this->StopBuildButton->SetEnabled(this->pBuild != NULL);
	this->ExecuteButton->SetEnabled(bCanRun);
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
	this->OutputItem->SetChecked(this->bOutput && this->Output.Current() == OUTPUT_BUILD);
	this->ErrorsItem->SetChecked(this->bOutput && this->Output.Current() == OUTPUT_ERRORS);
	this->SyncItem->SetEnabled(this->Current() && this->ProjectOf(this->Current()->Path()));
	this->NumbersItem->SetChecked(this->Chosen.bLineNumbers);
	this->WrapItem->SetChecked(this->Chosen.bWrap);
	this->WhiteSpaceItem->SetChecked(this->Chosen.bWhiteSpace);
	this->AutomaticItem->SetChecked(this->Chosen.bAutomatic);
	this->CheckingItem->SetChecked(this->Chosen.bChecking);
	this->DescribingItem->SetChecked(this->Chosen.bDescribing);
}

//Displays it and goes there, or hides it when it has the focus already.
void MainForm::OnShowProject(Component *pSender)
{
	this->bPane = !(this->bPane && (this->Pane.Focused() || this->SearchBox.Focused()));
	this->PlaceControls();
	if(this->bPane)
	{
		(void)this->Pane.Focus();
	}
	else{
		this->FocusDocument();
	}
}

//The buttons at the panes.
void MainForm::OnTogglePane(Component *pSender)
{
	const bool bFocused = this->Pane.Focused() || this->SearchBox.Focused();
	this->bPane = !this->bPane;
	this->PlaceControls();
	if(!this->bPane && bFocused)
	{
		this->FocusDocument();
	}
}

void MainForm::OnToggleOutput(Component *pSender)
{
	const bool bFocused = this->bOutput && this->Output.CurrentControl()->Focused();
	this->bOutput = !this->bOutput;
	this->bOpenedToDebug = false;
	this->PlaceControls();
	if(bFocused)
	{
		this->FocusDocument();
	}
}

//A click on a tab of the collapsed pane opens it.
void MainForm::OnOutputTabClicked(Component *pSender)
{
	if(!this->bOutput)
	{
		this->OnToggleOutput(pSender);
	}
}

void MainForm::ShowOutputTab(OUTPUTTAB eTab)
{
	this->bOutput = !(this->bOutput && this->Output.Current() == eTab && this->Output.CurrentControl()->Focused());
	this->bOpenedToDebug = false;
	this->PlaceControls();
	if(this->bOutput)
	{
		this->Output.Show(eTab);
		(void)this->Output.CurrentControl()->Focus();
	}
	else{
		this->FocusDocument();
	}
}

void MainForm::OnShowOutput(Component *pSender)
{
	this->ShowOutputTab(OUTPUT_BUILD);
}

void MainForm::OnShowErrors(Component *pSender)
{
	this->ShowOutputTab(OUTPUT_ERRORS);
}

void MainForm::FocusDocument(void)
{
	if(this->Current())
	{
		this->Current()->Focus();
	}
}

void MainForm::OnLineNumbers(Component *pSender)
{
	this->Chosen.bLineNumbers = !this->Chosen.bLineNumbers;
	this->UseOptions();
}

void MainForm::OnWrap(Component *pSender)
{
	this->Chosen.bWrap = !this->Chosen.bWrap;
	this->UseOptions();
}

void MainForm::OnWhiteSpace(Component *pSender)
{
	this->Chosen.bWhiteSpace = !this->Chosen.bWhiteSpace;
	this->UseOptions();
}

void MainForm::OnOptions(Component *pSender)
{
	OptionsForm Form(this->Chosen);
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		this->Chosen = Form.Chosen();
		this->UseOptions();
		this->SaveSettings();
	}
}

void MainForm::OnAutomatic(Component *pSender)
{
	this->Chosen.bAutomatic = !this->Chosen.bAutomatic;
	this->UseOptions();
}

void MainForm::OnChecking(Component *pSender)
{
	this->Chosen.bChecking = !this->Chosen.bChecking;
	this->UseOptions();
}

void MainForm::OnDescribing(Component *pSender)
{
	this->Chosen.bDescribing = !this->Chosen.bDescribing;
	this->UseOptions();
}

//While typing, so no message box. Without it, nobody knows why there is no list. The status bar soon has something else, so the output has it too, once.
void MainForm::OnNoCompletion(Component *pSender)
{
	String Why = String("Names can not be completed: ") + this->Completion.WhyNot();
	(void)this->Completion.CanAsk(&Why);
	this->ShowMessage(Why.Text());
	if(!this->WhyNoCompletion.Is(Why.Text()))
	{
		this->WhyNoCompletion = Why;
		this->Output.Append(OUTPUT_BUILD, (Why + "\n").Text());
	}
}

void MainForm::OnActivated(Component *pSender)
{
	this->RefreshFiles();
	this->CheckDisk(false);
	this->Completion.Recheck();
}

void MainForm::OnExit(Component *pSender)
{
	this->Close();
}

bool MainForm::OnClosing(void)
{
	if(!this->CloseSolution())
	{
		return false;
	}
	this->SaveSettings();
	return Form::OnClosing();
}

void MainForm::OnKeyHelp(Component *pSender)
{
	MessageBox::Show(this,
		"Ctrl+Shift+B, F7:  Build solution\n"
		"Ctrl+B, Ctrl+F7:  Build the project, compile this file\n"
		"Ctrl+Break:  Stop build\n"
		"F8, Shift+F8:  Next and previous error\n"
		"Alt+F7, Alt+Enter:  Properties\n"
		"\n"
		"F5, Ctrl+F5:  Start or continue, start without debugging\n"
		"Shift+F5, Ctrl+Shift+F5:  Stop, restart\n"
		"F9:  Toggle breakpoint\n"
		"F10, F11, Shift+F11:  Step over, into, out\n"
		"Ctrl+F10, Ctrl+Break:  Run to cursor, break\n"
		"Shift+F9:  QuickWatch\n"
		"\n"
		"Ctrl+Alt+L, Ctrl+;  Solution Explorer, search in it\n"
		"Ctrl+Alt+O:  Output\n"
		"Ctrl+Shift+A, Shift+Alt+A:  Add new item, existing item\n"
		"Ctrl+Tab, Ctrl+F4:  Next file, close file\n"
		"Shift+F7:  A form in the designer, or as text\n"
		"\n"
		"Ctrl+F, F3, Shift+F3:  Find, next, previous\n"
		"Ctrl+F3, Ctrl+Shift+F:  Find the word at the cursor, in files\n"
		"Ctrl+H, Ctrl+G:  Replace, go to line\n"
		"F12, Ctrl+F12:  Go to definition, declaration\n"
		"Ctrl+-, Ctrl+Shift+-:  Go back, forward\n"
		"Ctrl+], Ctrl+Shift+G:  Matching brace, header of this #include\n"
		"Ctrl+Space, Ctrl+Shift+Space:  Complete the word, parameters\n"
		"Ctrl+K, Ctrl+C and Ctrl+K, Ctrl+U:  Comment, uncomment lines\n"
		"Ctrl+K, Ctrl+K and Ctrl+K, Ctrl+N or P:  Bookmark, next, previous\n"
		"Ctrl+D, Alt+Up, Alt+Down:  Duplicate line, move lines\n"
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
