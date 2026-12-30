////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORMDOCUMENTS_CPP_
#define _VISUALDEV_MAINFORMDOCUMENTS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: the tabs, editing and finding.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "FormDesigner.h"
#include "MainForm.h"
#include "TOSVersion.H"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The tabs.

Document *MainForm::Current(void)
{
	const int iTab = this->Tabs.SelectedIndex();
	return (iTab >= 0 && iTab < (int)this->Documents.Count()) ? this->Documents[iTab] : NULL;
}

ScintillaEditor *MainForm::FocusedEditor(void)
{
	OutputView *pView = (this->Output.Current() == OUTPUT_ERRORS) ? NULL : this->Output.View(this->Output.Current());
	Document *pDocument = this->Current();
	return (pView && pView->Focused()) ? (ScintillaEditor *)pView : (pDocument && !pDocument->IsDesigned()) ? (ScintillaEditor *)&pDocument->Editor : NULL;
}

int MainForm::IndexOfPath(const String &Path)
{
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument]->Path().IsSameName(Path.Text()))
		{
			return (int)uDocument;
		}
	}
	return -1;
}

Document *MainForm::AddDocument(void)
{
	Document *pDocument = new Document();
	pDocument->SetOptions(&this->Chosen);
	pDocument->SetArea(this->Empty.Width(), this->Empty.Height());
	pDocument->Editor.SetContextMenu(&this->CodeMenu);
	pDocument->Editor.CursorMoved.Add(this, &MainForm::OnCursor);
	pDocument->Editor.Changed.Add(this, &MainForm::OnChanged);
	pDocument->Editor.LinkClicked.Add(this, &MainForm::OnDefinition);
	pDocument->Editor.MouseRested.Add(this, &MainForm::OnMouseRested);
	pDocument->Editor.MarkClicked.Add(this, &MainForm::OnMarkClicked);
	this->Completion.Add(pDocument);
	pDocument->Editor.SetVisible(false);
	this->Empty.Add(&pDocument->Editor);
	this->Documents.Add(pDocument);
	const int iTab = this->Tabs.Add("");
	if(iTab == this->Tabs.SelectedIndex())
	{
		this->OnTab(this); //The first one is selected without an event.
	}
	else{
		this->Tabs.SetSelectedIndex(iTab);
	}
	return pDocument;
}

Document *MainForm::OpenDocument(const String &Path, bool bQuiet)
{
	const int iOpen = this->IndexOfPath(Path);
	if(iOpen >= 0)
	{
		this->Tabs.SetSelectedIndex(iOpen);
		this->Documents[iOpen]->Focus();
		return this->Documents[iOpen];
	}
	//Checked before there is a tab for it.
	SYSFILEINFO Info;
	if(!FileSystem::GetFileInfo(Path.Text(), &Info) || (Info.uAttributes & FILEATTRIB_DIRECTORY))
	{
		if(!bQuiet)
		{
			this->ShowError(Path + " does not exist.");
		}
		return NULL;
	}
	if(this->Documents.Count() == 1 && this->Documents[0]->IsUnused())
	{
		(void)this->CloseDocument(0);
	}
	Document *pDocument = this->AddDocument();
	String Why;
	if(!pDocument->Load(Path.Text(), &Why))
	{
		(void)this->CloseDocument(this->Documents.Count() - 1);
		if(!bQuiet)
		{
			this->ShowError(Why);
		}
		return NULL;
	}
	this->Completion.Show(pDocument);
	this->MarkErrors(pDocument);
	this->ShowBreakpoints(pDocument);
	if(FormFile::IsFormFile(Path))
	{
		(void)this->ShowDesign(pDocument, true);
	}
	this->ShowTabText(this->Documents.Count() - 1);
	this->OnCursor(this);
	this->UpdateState();
	this->Follow();
	const Project *pProject = this->ProjectOf(Path);
	if(pProject && pProject->IsMade(pProject->RelativePath(Path)))
	{
		pDocument->Editor.SetReadOnly(true); //It would be written again.
		this->ShowMade();
	}
	return pDocument;
}

void MainForm::Follow(void)
{
	Document *pCurrent = this->Current();
	const String Path = pCurrent ? pCurrent->Path() : String();
	const Project *pProject = this->ProjectOf(Path);
	this->Output.Errors.SetCurrent(pProject ? pProject->Name : String(), Path);
	if(pProject && !this->bFilling && !this->Pane.Focused())
	{
		(void)this->Pane.SelectPath(Path);
	}
}

void MainForm::ShowTabText(uint uDocument)
{
	Document *pDocument = this->Documents[uDocument];
	this->Tabs.SetTabText(uDocument, (pDocument->Name() + (pDocument->IsModified() ? " *" : "")).Text());
}

//In the status bar, why nothing can be typed. It goes away with the next tab.
void MainForm::ShowMade(void)
{
	Document *pCurrent = this->Current();
	const bool bMade = pCurrent && pCurrent->Editor.ReadOnly();
	if(bMade || this->bMadeShown)
	{
		this->ShowMessage(bMade ? (pCurrent->Name() + " is made by Visual Dev: it can not be changed here.").Text() : "");
	}
	this->bMadeShown = bMade;
}

void MainForm::OnTab(Component *pSender)
{
	Document *pCurrent = this->Current();
	this->ShowMade();
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument] != pCurrent)
		{
			this->Documents[uDocument]->SetShown(false);
		}
	}
	if(pCurrent)
	{
		pCurrent->SetShown(true);
		if(pCurrent->IsDesigned())
		{
			pCurrent->Designer()->SetResources(this->ResourcesOf(pCurrent->Path())); //There can be other images now.
		}
		pCurrent->Focus();
	}
	this->Completion.Show(pCurrent);
	this->Follow();
	this->OnCursor(this);
	this->UpdateState();
}

void MainForm::OnCursor(Component *pSender)
{
	Document *pDocument = this->Current();
	char sPlace[64] = "";
	if(pDocument && pDocument->IsDesigned())
	{
		snprintf(sPlace, sizeof(sPlace), "%s", pDocument->Designer()->PlaceText().Text());
	}
	else if(pDocument)
	{
		//What is wrong there. Something else that was displayed since then stays.
		const char *sProblem = pDocument->Editor.SquiggleText(pDocument->Editor.CursorPosition());
		if(sProblem || (!this->CursorProblem.IsEmpty() && this->CursorProblem.Is(this->Status.Text())))
		{
			this->ShowMessage(sProblem ? sProblem : "");
		}
		this->CursorProblem = sProblem ? sProblem : "";
		snprintf(sPlace, sizeof(sPlace), "Ln %d, Col %d", pDocument->Editor.CursorLine() + 1, pDocument->Editor.CursorColumn() + 1);
	}
	this->Status.SetPanelText(this->PlacePanel, sPlace);
	this->Status.SetPanelText(this->ModePanel, (!pDocument || pDocument->IsDesigned()) ? "" : pDocument->Editor.Overwrite() ? "OVR" : "INS");
}

void MainForm::OnChanged(Component *pSender)
{
	const int iTab = this->Tabs.SelectedIndex();
	if(this->Current())
	{
		this->ShowTabText(iTab);
	}
	this->OnCursor(this);
	this->UpdateState();
}

bool MainForm::SaveDocument(Document *pDocument, bool bAsk)
{
	String Path = pDocument->Path();
	if(bAsk || Path.IsEmpty())
	{
		SaveFileDialog Dialog;
		if(!Path.IsEmpty() || this->Work.IsOpen())
		{
			Dialog.SetDirectory((Path.IsEmpty() ? this->Work.Directory() : Files::Directory(Path)).Text());
		}
		Dialog.SetFileName(pDocument->Name().Text());
		if(Dialog.ShowDialog(this) != DIALOG_OK)
		{
			return false;
		}
		Path = Dialog.FileName();
		const int iOther = this->IndexOfPath(Path);
		if(iOther >= 0 && this->Documents[iOther] != pDocument)
		{
			this->ShowError(Path + " is open in another tab. Close that one first.");
			return false;
		}
	}
	if(this->Chosen.bTrim && !pDocument->IsDesigned() && !pDocument->Editor.ReadOnly() && !Files::Extension(Path).IsSameName(".md")) //There, two spaces are a line break.
	{
		pDocument->Editor.TrimLines();
	}
	String Why;
	if(!pDocument->Save(Path.Text(), &Why))
	{
		this->ShowError(Why);
		return false;
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->ShowTabText(uDocument);
	}
	if(this->ProjectOf(Path))
	{
		if(this->MakeCode(Path))
		{
			this->Completion.Restart();
		}
		this->CheckDisk(false); //What is made from it can be open too.
	}
	if(this->Work.IsOpen())
	{
		this->RefreshFiles(); //It can be a new one, or that of a project.
	}
	this->UpdateState();
	return true;
}

bool MainForm::SaveAll(void)
{
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		if(pDocument->IsModified() && !pDocument->Path().IsEmpty() && !this->SaveDocument(pDocument, false))
		{
			return false;
		}
	}
	return true;
}

bool MainForm::AskToSave(Document *pDocument)
{
	if(!pDocument->IsModified())
	{
		return true;
	}
	const int iAnswer = MessageBox::Show(this, (String("Save the changes to ") + pDocument->Name() + "?").Text(), TOS_APP_NAME, MB_YESNOCANCEL,
		ICON_QUESTION);
	return iAnswer == DIALOG_NO || (iAnswer == DIALOG_YES && this->SaveDocument(pDocument, false));
}

bool MainForm::CloseDocument(uint uDocument)
{
	Document *pDocument = this->Documents[uDocument];
	if(!this->AskToSave(pDocument))
	{
		return false;
	}
	if(!pDocument->IsModified())
	{
		this->ReadBreakpoints(pDocument); //They are still there without the tab.
	}
	this->RemoveDocument(uDocument);
	return true;
}

void MainForm::RemoveDocument(uint uDocument)
{
	Document *pDocument = this->Documents[uDocument];
	List<Document *> Rest;
	for(uint uOther = 0; uOther < this->Documents.Count(); uOther++)
	{
		if(uOther != uDocument)
		{
			Rest.Add(this->Documents[uOther]);
		}
	}
	this->Documents = Rest;
	this->Empty.Remove(&pDocument->Editor);
	this->Completion.Remove(pDocument);
	delete pDocument;
	this->Tabs.Remove(uDocument); //Raises OnTab() when it was the current one.
	if(!this->Documents.Count())
	{
		this->OnTab(this);
	}
}

bool MainForm::CloseAll(void)
{
	//All questions first: after "Cancel" nothing is closed.
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument]->IsModified())
		{
			this->Tabs.SetSelectedIndex(uDocument);
			if(!this->AskToSave(this->Documents[uDocument]))
			{
				return false;
			}
		}
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		this->Empty.Remove(&this->Documents[uDocument]->Editor);
		this->Completion.Remove(this->Documents[uDocument]);
		delete this->Documents[uDocument];
	}
	this->Documents.Clear();
	this->Tabs.Clear();
	this->OnTab(this);
	return true;
}

void MainForm::OnCloseTab(Component *pSender)
{
	(void)this->CloseDocument(this->Tabs.ClosingIndex());
}

void MainForm::OnNew(Component *pSender)
{
	char sName[32];
	snprintf(sName, sizeof(sName), "Untitled%u", ++this->uUntitled);
	Document *pDocument = this->AddDocument();
	pDocument->SetUntitled(sName);
	this->ShowTabText(this->Documents.Count() - 1);
	this->UpdateState();
}

//Files that were dropped on the form open like with File, Open: a solution or project, else a tab for each.
void MainForm::OnFilesDropped(Component *pSender)
{
	List<String> Paths;
	for(uint uFile = 0; uFile < this->DragFileCount(); uFile++)
	{
		Paths.Add(String(this->DragFiles()[uFile]));
	}
	for(uint uFile = 0; uFile < Paths.Count(); uFile++)
	{
		if(Solution::IsSolutionFile(Paths[uFile]))
		{
			(void)this->OpenSolution(Paths[uFile]);
		}
		else{
			SYSFILEINFO Info;
			if(!FileSystem::GetFileInfo(Paths[uFile].Text(), &Info) || !(Info.uAttributes & FILEATTRIB_DIRECTORY))
			{
				(void)this->OpenDocument(Paths[uFile]);
			}
		}
	}
}

void MainForm::OnOpen(Component *pSender)
{
	OpenFileDialog Dialog;
	Document *pCurrent = this->Current();
	if(pCurrent && !pCurrent->Path().IsEmpty())
	{
		Dialog.SetDirectory(Files::Directory(pCurrent->Path()).Text());
	}
	else if(this->Work.IsOpen())
	{
		Dialog.SetDirectory(this->Work.Directory().Text());
	}
	if(Dialog.ShowDialog(this) == DIALOG_OK)
	{
		const String Path(Dialog.FileName());
		if(Solution::IsSolutionFile(Path))
		{
			(void)this->OpenSolution(Path);
		}
		else{
			(void)this->OpenDocument(Path);
		}
	}
}

void MainForm::OnSave(Component *pSender)
{
	if(this->Current())
	{
		(void)this->SaveDocument(this->Current(), false);
	}
}

void MainForm::OnSaveAs(Component *pSender)
{
	if(this->Current())
	{
		(void)this->SaveDocument(this->Current(), true);
	}
}

void MainForm::OnSaveAll(Component *pSender)
{
	(void)this->SaveAll();
}

void MainForm::OnClose(Component *pSender)
{
	if(this->Current())
	{
		(void)this->CloseDocument(this->Tabs.SelectedIndex());
	}
}

void MainForm::OnCloseAll(Component *pSender)
{
	(void)this->CloseAll();
}

void MainForm::OnCloseOthers(Component *pSender)
{
	const Document *pKeep = this->Current();
	for(uint uDocument = this->Documents.Count(); uDocument > 0; uDocument--)
	{
		if(this->Documents[uDocument - 1] != pKeep && !this->CloseDocument(uDocument - 1))
		{
			return;
		}
	}
}

void MainForm::OnCopyTabPath(Component *pSender)
{
	if(this->Current() && !this->Current()->Path().IsEmpty())
	{
		(void)Clipboard::SetText(this->Current()->Path().Text(), this->Current()->Path().Length());
	}
}

void MainForm::OnNextTab(Component *pSender)
{
	if(this->Documents.Count())
	{
		this->Tabs.SetSelectedIndex((this->Tabs.SelectedIndex() + 1) % this->Documents.Count());
	}
}

void MainForm::OnPreviousTab(Component *pSender)
{
	if(this->Documents.Count())
	{
		this->Tabs.SetSelectedIndex((this->Tabs.SelectedIndex() + this->Documents.Count() - 1) % this->Documents.Count());
	}
}

void MainForm::OnDocumentsMenu(Component *pSender)
{
	this->FilesItem->SubMenu()->Clear();
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		MenuItem *pItem = this->FilesItem->SubMenu()->Add(this->Tabs.TabText(uDocument), this, &MainForm::OnPickDocument);
		pItem->SetTag((void *)(size_t)uDocument);
		pItem->SetChecked((int)uDocument == this->Tabs.SelectedIndex());
	}
}

void MainForm::OnPickDocument(Component *pSender)
{
	this->Tabs.SetSelectedIndex((int)(size_t)((MenuItem *)pSender)->Tag());
}

//Without changes it is read again at once, otherwise the user decides.
void MainForm::CheckDisk(bool bQuiet)
{
	if(this->bBusy)
	{
		return;
	}
	this->bBusy = true;
	bool bRead = false;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		if(!pDocument->ChangedOnDisk() || (bQuiet && pDocument->IsModified()))
		{
			continue;
		}
		if(!pDocument->IsModified() || MessageBox::Show(this, (pDocument->Path()
			+ " was changed by another application.\n\nRead it again, and lose the changes that were made here?").Text(), TOS_APP_NAME, MB_YESNO,
			ICON_QUESTION) == DIALOG_YES)
		{
			String Why;
			if(!pDocument->Load(pDocument->Path().Text(), &Why))
			{
				this->ShowError(Why);
			}
			this->MarkErrors(pDocument);
			this->ShowBreakpoints(pDocument);
			bRead = true;
		}
		pDocument->Remember();
		this->ShowTabText(uDocument);
	}
	if(bRead && this->Target.State() == DEBUG_STOPPED)
	{
		this->ShowPlace(); //The arrow went with the text.
	}
	this->bBusy = false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Editing.

EditTarget *MainForm::FocusedTarget(void)
{
	Document *pDocument = this->Current();
	EditTarget *pTarget = (pDocument && pDocument->IsDesigned()) ? pDocument->Designer()->Target() : NULL;
	return this->Tip.Editor() ? this->Tip.Editor() : this->Values.Editor() ? this->Values.Editor() : pTarget ? pTarget : (EditTarget *)this->FocusedEditor();
}

void MainForm::OnEditMenu(Component *pSender)
{
	Document *pDocument = this->Current();
	ScintillaEditor *pEditor = (pDocument && pDocument->IsDesigned()) ? (ScintillaEditor *)&pDocument->Editor : this->FocusedEditor();
	this->UndoItem->SetEnabled(pEditor && !pEditor->ReadOnly() && pEditor->CanUndo());
	this->RedoItem->SetEnabled(pEditor && !pEditor->ReadOnly() && pEditor->CanRedo());
	EditTarget *pTarget = this->FocusedTarget();
	this->CutItem->SetEnabled(pTarget && pTarget->CanCut());
	this->CopyItem->SetEnabled(pTarget && pTarget->CanCopy());
	this->PasteItem->SetEnabled(pTarget && pTarget->CanPaste());
}

void MainForm::OnUndo(Component *pSender)
{
	Document *pDocument = this->Current();
	if(pDocument && pDocument->IsDesigned())
	{
		pDocument->Designer()->Undo(false);
	}
	else if(pDocument)
	{
		pDocument->Editor.Undo();
	}
}

void MainForm::OnRedo(Component *pSender)
{
	Document *pDocument = this->Current();
	if(pDocument && pDocument->IsDesigned())
	{
		pDocument->Designer()->Undo(true);
	}
	else if(pDocument)
	{
		pDocument->Editor.Redo();
	}
}

void MainForm::OnCut(Component *pSender)
{
	if(this->FocusedTarget())
	{
		this->FocusedTarget()->Cut();
	}
}

void MainForm::OnCopy(Component *pSender)
{
	if(this->FocusedTarget())
	{
		this->FocusedTarget()->Copy();
	}
}

void MainForm::OnPaste(Component *pSender)
{
	if(this->FocusedTarget() && this->FocusedTarget()->CanPaste())
	{
		this->FocusedTarget()->Paste();
	}
}

void MainForm::OnSelectAll(Component *pSender)
{
	if(this->FocusedTarget())
	{
		this->FocusedTarget()->SelectAll();
	}
}

void MainForm::OnCutLine(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.CutLine();
	}
}

void MainForm::OnDeleteLine(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.DeleteLine();
	}
}

void MainForm::OnDuplicate(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.Send(SCI_SELECTIONDUPLICATE); //The line, if nothing is selected.
	}
}

void MainForm::OnMoveUp(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.Send(SCI_MOVESELECTEDLINESUP);
	}
}

void MainForm::OnMoveDown(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.Send(SCI_MOVESELECTEDLINESDOWN);
	}
}

//What starts a comment up to the end of the line in this file. NULL if there is no such thing.
static const char *CommentStart(const String &Path)
{
	static const struct {
		const char *sExtension;
		const char *sStart;
	} gStarts[] = {
		{ ".asm", ";" }, { ".s", "#" }, { ".yaml", "#" }, { ".form", "#" }, { ".py", "#" }, { ".mak", "#" }, { ".bat", "REM " }, { ".sql", "--" },
		{ ".json", NULL }, { PROJECT_EXTENSION, NULL }, { SOLUTION_EXTENSION, NULL }, { ".md", NULL }, { ".txt", NULL }, { ".html", NULL }
	};
	const String Extension = Files::Extension(Path);
	for(uint uStart = 0; uStart < sizeof(gStarts) / sizeof(gStarts[0]); uStart++)
	{
		if(Extension.IsSameName(gStarts[uStart].sExtension))
		{
			return gStarts[uStart].sStart;
		}
	}
	return "//";
}

//The lines of the selection. They become comments at the smallest indent of them, as one step to undo.
void MainForm::CommentLines(bool bComment)
{
	Document *pDocument = this->Current();
	const char *sStart = pDocument ? CommentStart(pDocument->Path()) : NULL;
	if(!sStart || pDocument->IsDesigned() || pDocument->Editor.ReadOnly())
	{
		this->ShowMessage("This file has no comments of one line, or can not be changed.");
		return;
	}
	CodeEditor *pEditor = &pDocument->Editor;
	const long iStart = pEditor->Send(SCI_GETSELECTIONSTART);
	const long iEnd = pEditor->Send(SCI_GETSELECTIONEND);
	const int iFirst = (int)pEditor->Send(SCI_LINEFROMPOSITION, iStart);
	int iLast = (int)pEditor->Send(SCI_LINEFROMPOSITION, iEnd);
	iLast -= (iLast > iFirst && pEditor->Send(SCI_POSITIONFROMLINE, iLast) == iEnd) ? 1 : 0; //Nothing of that line is selected.
	const uint uStart = strlen(sStart);
	uint uIndent = ~0U;
	for(int iLine = iFirst; iLine <= iLast; iLine++)
	{
		const String Line = CodeEditor::LineText(pEditor, iLine);
		uint uSpaces = 0;
		while(Line.Text()[uSpaces] == ' ' || Line.Text()[uSpaces] == '\t')
		{
			uSpaces++;
		}
		uIndent = (Line.Text()[uSpaces] && uSpaces < uIndent) ? uSpaces : uIndent;
	}
	pEditor->Send(SCI_BEGINUNDOACTION);
	for(int iLine = iFirst; iLine <= iLast; iLine++)
	{
		const String Line = CodeEditor::LineText(pEditor, iLine);
		const long iLineStart = pEditor->Send(SCI_POSITIONFROMLINE, iLine);
		uint uSpaces = 0;
		while(Line.Text()[uSpaces] == ' ' || Line.Text()[uSpaces] == '\t')
		{
			uSpaces++;
		}
		if(bComment && Line.Text()[uSpaces])
		{
			pEditor->Send(SCI_INSERTTEXT, iLineStart + uIndent, sStart);
		}
		else if(!bComment && strnicmp(Line.Text() + uSpaces, sStart, uStart) == 0)
		{
			pEditor->Send(SCI_DELETERANGE, iLineStart + uSpaces, (long)uStart);
		}
	}
	pEditor->Send(SCI_ENDUNDOACTION);
}

void MainForm::OnComment(Component *pSender)
{
	this->CommentLines(true);
}

void MainForm::OnUncomment(Component *pSender)
{
	this->CommentLines(false);
}

void MainForm::OnUpperCase(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.ChangeCase(true);
	}
}

void MainForm::OnLowerCase(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.ChangeCase(false);
	}
}

void MainForm::OnComplete(Component *pSender)
{
	String Why;
	if(!this->Completion.Ask(&Why))
	{
		this->ShowMessage(Why.Text());
	}
}

void MainForm::OnParameters(Component *pSender)
{
	String Why;
	if(!this->Completion.AskParameters(&Why))
	{
		this->ShowMessage(Why.Text());
	}
}

void MainForm::OnBrace(Component *pSender)
{
	if(this->Current() && !this->Current()->Editor.GoToMatchingBrace())
	{
		this->ShowMessage("There is no brace here, or it has no other one.");
	}
}

void MainForm::OnBookmark(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.ToggleBookmark();
	}
}

void MainForm::OnNextBookmark(Component *pSender)
{
	if(this->Current() && !this->Current()->Editor.GoToBookmark(true))
	{
		this->ShowMessage("This file has no bookmarks.");
	}
}

void MainForm::OnPreviousBookmark(Component *pSender)
{
	if(this->Current() && !this->Current()->Editor.GoToBookmark(false))
	{
		this->ShowMessage("This file has no bookmarks.");
	}
}

void MainForm::OnClearBookmarks(Component *pSender)
{
	if(this->Current())
	{
		this->Current()->Editor.ClearMarks(LINEMARK_BOOKMARK);
	}
}

void MainForm::OnGoToLine(Component *pSender)
{
	Document *pDocument = this->Current();
	char sLine[16];
	if(!pDocument)
	{
		return;
	}
	snprintf(sLine, sizeof(sLine), "%d", pDocument->Editor.CursorLine() + 1);
	if(InputBox::Show(this, "Go to line", "Line:", sLine, sizeof(sLine)) && atoi(sLine) > 0)
	{
		this->Leave();
		pDocument->Editor.GoToLine(atoi(sLine) - 1);
	}
}

//Both are from 1, or iColumn is 0 for the start of the line.
void MainForm::GoTo(const String &Path, int iLine, int iColumn)
{
	const HistoryPlace From = this->Here();
	Document *pDocument = this->OpenDocument(Path);
	if(!pDocument)
	{
		return;
	}
	this->History.Leave(From);
	if(pDocument->IsDesigned())
	{
		(void)this->ShowDesign(pDocument, false);	//It has no lines.
	}
	pDocument->Editor.GoToPlace(iLine - 1, (iColumn > 0) ? iColumn - 1 : 0);
	pDocument->Focus();
	this->UpdateState();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Finding.

void MainForm::FindAgain(bool bOpposite)
{
	Document *pDocument = this->Current();
	if(!pDocument)
	{
		return;
	}
	if(this->FindWhat.Find.IsEmpty())
	{
		this->OnFind(this);
		return;
	}
	bool bWrapped;
	const uint uFlags = this->FindWhat.uFlags ^ (bOpposite ? FIND_UP : 0);
	if(!pDocument->Editor.Find(this->FindWhat.Find.Text(), &bWrapped, uFlags))
	{
		this->ShowMessage((String("\"") + this->FindWhat.Find + "\" was not found.").Text());
	}
	else{
		this->ShowMessage(!bWrapped ? "" : (uFlags & FIND_UP) ? "Continued at the end of the file." : "Continued at the top of the file.");
	}
}

void MainForm::OnFind(Component *pSender)
{
	Document *pDocument = this->Current();
	if(!pDocument)
	{
		return;
	}
	const String Word = pDocument->Editor.WordAtCursor();
	this->FindWhat.Find = Word.IsEmpty() ? this->FindWhat.Find : Word;
	FindDialog Form(FINDMODE_FIND, &this->FindWhat, NULL);
	if(Form.ShowDialog(this) == DIALOG_OK)
	{
		this->FindAgain(false);
	}
}

void MainForm::OnFindNext(Component *pSender)
{
	this->FindAgain(false);
}

void MainForm::OnFindPrevious(Component *pSender)
{
	this->FindAgain(true);
}

void MainForm::OnFindWord(Component *pSender)
{
	if(this->Current())
	{
		this->FindWhat.Find = this->Current()->Editor.WordAtCursor();
		this->FindWhat.uFlags &= ~FIND_UP;
		this->FindAgain(false);
	}
}

void MainForm::OnFindWordUp(Component *pSender)
{
	if(this->Current())
	{
		this->FindWhat.Find = this->Current()->Editor.WordAtCursor();
		this->FindWhat.uFlags |= FIND_UP;
		this->FindAgain(false);
	}
}

void MainForm::OnReplace(Component *pSender)
{
	Document *pDocument = this->Current();
	if(pDocument)
	{
		const String Word = pDocument->Editor.WordAtCursor();
		this->FindWhat.Find = Word.IsEmpty() ? this->FindWhat.Find : Word;
		FindDialog Form(FINDMODE_REPLACE, &this->FindWhat, &pDocument->Editor);
		(void)Form.ShowDialog(this);
	}
}

//The files of the solution, or those that are open when there is none. It reads them from the disk, so they are saved first.
void MainForm::OnFindInFiles(Component *pSender)
{
	const String Word = this->Current() ? this->Current()->Editor.WordAtCursor() : String();
	this->FindWhat.Find = Word.IsEmpty() ? this->FindWhat.Find : Word;
	FindDialog Form(FINDMODE_FILES, &this->FindWhat, NULL);
	if(Form.ShowDialog(this) != DIALOG_OK || !this->SaveAll())
	{
		return;
	}
	this->Search.Start(this->FindWhat.Find, this->FindWhat.uFlags);
	const FINDSCOPE eScope = this->FindWhat.eScope;
	const Project *pCurrent = this->CurrentProject();
	for(uint uProject = 0; uProject < this->Work.Count(); uProject++)
	{
		const Project *pProject = this->Work.At(uProject);
		if(eScope == FINDSCOPE_SOLUTION || (eScope == FINDSCOPE_PROJECT && pProject == pCurrent))
		{
			for(uint uFile = 0; uFile < pProject->Files().Count(); uFile++)
			{
				this->Search.AddFile(pProject->FullPath(pProject->Files()[uFile]));
			}
		}
	}
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		const String &Path = pDocument->Path();
		if(!Path.IsEmpty() && (eScope == FINDSCOPE_OPEN || (eScope == FINDSCOPE_DOCUMENT && pDocument == this->Current())
			|| (eScope == FINDSCOPE_SOLUTION && !this->ProjectOf(Path))))
		{
			this->Search.AddFile(Path);
		}
	}
	char sHeaders[APPLICATION_MAX_PATH];
	if(this->FindWhat.bSystem && FindSystemFile(DEVELOPMENT_DIRECTORY "\\Includes", sHeaders))
	{
		this->Search.AddTree(sHeaders);
	}
	this->bOutput = true;
	this->iErrorLine = -1;
	this->PlaceControls();
	this->Output.Show(OUTPUT_FIND);
	this->Output.ClearText(OUTPUT_FIND);
	this->Output.Append(OUTPUT_FIND, (String("Searching for \"") + this->FindWhat.Find + "\"...\n").Text());
	this->Poll.Start();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Where a name is defined, and the way back.

void MainForm::Locate(bool bDeclaration)
{
	String Why("Looking for it...");
	(void)this->Completion.Locate(bDeclaration, &Why);
	this->ShowMessage(Why.Text());
}

void MainForm::OnDefinition(Component *pSender)
{
	this->Locate(false);
}

void MainForm::OnDeclaration(Component *pSender)
{
	this->Locate(true);
}

void MainForm::OnPlacesFound(Component *pSender)
{
	const List<CodePlace> Places = this->Completion.Places(); //A copy: it can ask again when a file is opened.
	const String Name = this->Completion.PlaceName();
	if(this->Completion.WentOn())
	{
		this->ShowMessage("");
		return;
	}
	if(!Places.Count())
	{
		this->ShowMessage(Name.IsEmpty() ? "There is no name here." : (String("\"") + Name + "\" was not found.").Text());
		return;
	}
	this->ShowMessage("");
	if(Places.Count() > 1)
	{
		//All of them, like what Find in Files finds: F8 goes to the next one.
		String Lines;
		for(uint uPlace = 0; uPlace < Places.Count(); uPlace++)
		{
			char sPlace[32];
			snprintf(sPlace, sizeof(sPlace), ":%d:%d: ", Places[uPlace].iLine + 1, Places[uPlace].iColumn + 1);
			const String Line = this->Completion.LineOf(Places[uPlace]);
			const char *sText = Line.Text();
			while(IsSpace(*sText))
			{
				sText++;
			}
			Lines += Places[uPlace].Path + sPlace + sText + "\n";
		}
		this->Search.Stop();
		this->bOutput = true;
		this->PlaceControls();
		this->Output.Show(OUTPUT_FIND);
		this->Output.ClearText(OUTPUT_FIND);
		this->Output.Append(OUTPUT_FIND, Lines.Text());
		this->Output.SelectLine(OUTPUT_FIND, 0);
		this->iErrorLine = 0;
	}
	this->GoTo(Places[0].Path, Places[0].iLine + 1, Places[0].iColumn + 1);
}

HistoryPlace MainForm::Here(void)
{
	HistoryPlace Place;
	Document *pDocument = this->Current();
	if(pDocument)
	{
		Place.Path = pDocument->Path().IsEmpty() ? pDocument->Name() : pDocument->Path();
		Place.iLine = pDocument->Editor.CursorLine();
		Place.iColumn = (int)(pDocument->Editor.CursorPosition() - pDocument->Editor.Send(SCI_POSITIONFROMLINE, Place.iLine));
	}
	return Place;
}

void MainForm::Leave(void)
{
	this->History.Leave(this->Here());
	this->UpdateState();
}

//False if the file is not there any more.
bool MainForm::Return(const HistoryPlace &Place)
{
	Document *pDocument = NULL;
	for(uint uDocument = 0; uDocument < this->Documents.Count() && !pDocument; uDocument++)
	{
		if(this->Documents[uDocument]->Path().IsEmpty() && this->Documents[uDocument]->Name().Is(Place.Path.Text()))
		{
			pDocument = this->Documents[uDocument];
			this->Tabs.SetSelectedIndex(uDocument);
		}
	}
	pDocument = pDocument ? pDocument : this->OpenDocument(Place.Path, true);
	if(pDocument)
	{
		pDocument->Editor.GoToPlace(Place.iLine, Place.iColumn);
		pDocument->Focus();
		this->ShowMessage("");
	}
	return pDocument != NULL;
}

void MainForm::OnBack(Component *pSender)
{
	HistoryPlace Place;
	const HistoryPlace From = this->Here();
	while(this->History.Back(From, &Place) && !this->Return(Place))
	{
	}
	this->UpdateState();
}

void MainForm::OnForward(Component *pSender)
{
	HistoryPlace Place;
	const HistoryPlace From = this->Here();
	while(this->History.Forward(From, &Place) && !this->Return(Place))
	{
	}
	this->UpdateState();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The header of an #include.

String MainForm::FindHeader(const String &Name, bool bSystem)
{
	static const char * const gSystem[] = { DEVELOPMENT_DIRECTORY "\\Includes\\Newlib", DEVELOPMENT_DIRECTORY "\\Includes\\c++", DEVELOPMENT_DIRECTORY "\\Includes" };
	List<String> Places;
	if(!bSystem && !this->Current()->Path().IsEmpty())
	{
		Places.Add(Files::Directory(this->Current()->Path()));
	}
	const Project *pProject = this->ProjectOf(this->Current()->Path());
	const List<String> Headers = pProject ? pProject->AllHeaders() : List<String>();
	for(uint uHeaders = 0; uHeaders < Headers.Count(); uHeaders++)
	{
		Places.Add(pProject->FullPath(Headers[uHeaders]));
	}
	for(uint uSystem = 0; uSystem < sizeof(gSystem) / sizeof(gSystem[0]); uSystem++)
	{
		char sPath[APPLICATION_MAX_PATH];
		if(FindSystemFile(gSystem[uSystem], sPath))
		{
			Places.Add(String(sPath));
		}
	}
	for(uint uPlace = 0; uPlace < Places.Count(); uPlace++)
	{
		char sPath[APPLICATION_MAX_PATH];
		SYSFILEINFO Info;
		if(FullPath((Places[uPlace] + "\\" + Name).Text(), sPath) && FileSystem::GetFileInfo(sPath, &Info) && !(Info.uAttributes & FILEATTRIB_DIRECTORY))
		{
			return String(sPath);
		}
	}
	return String();
}

void MainForm::OnOpenHeader(Component *pSender)
{
	String Name;
	bool bSystem;
	if(!this->Current() || !this->Current()->Editor.IncludeAtCursor(&Name, &bSystem))
	{
		this->ShowMessage("There is no #include in this line.");
		return;
	}
	const String Path = this->FindHeader(Name, bSystem);
	if(Path.IsEmpty())
	{
		this->ShowError(Name + " was not found. The header directories are in the properties of the project.");
		return;
	}
	const HistoryPlace From = this->Here();
	if(this->OpenDocument(Path))
	{
		this->History.Leave(From);
		this->UpdateState();
	}
}

void MainForm::OnCodeMenu(Component *pSender)
{
	String Name;
	bool bSystem;
	CodeEditor *pEditor = this->Current() ? &this->Current()->Editor : NULL;
	const bool bInclude = pEditor && pEditor->IncludeAtCursor(&Name, &bSystem);
	this->OpenHeaderItem->SetText((String("&Open ") + (bInclude ? Name : String("the header"))).Text());
	this->OpenHeaderItem->SetEnabled(bInclude);
	this->CodeCutItem->SetEnabled(pEditor && pEditor->CanCut());
	this->CodeCopyItem->SetEnabled(pEditor && pEditor->CanCopy());
	this->CodePasteItem->SetEnabled(pEditor && pEditor->CanPaste());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
