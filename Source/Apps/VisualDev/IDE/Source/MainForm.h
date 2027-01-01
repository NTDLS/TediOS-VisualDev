////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORM_H_
#define _VISUALDEV_MAINFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm: the form of Visual Dev. The solution is at the left, the files in tabs, and the errors and the output at the bottom. The keys are those of
        Visual Studio.

    Its functions are in several files: MainForm.cpp has the controls and menus, MainFormDocuments.cpp the tabs, editing and finding,
        MainFormProject.cpp the solution, MainFormDesigner.cpp the forms, MainFormBuild.cpp building and running, and MainFormDebug.cpp debugging.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "MainFormDesign.h"

#include "Common/CodeTools/Solution.h"
#include "Common/FormFiles/ResourceFile.h"
#include "Common/FormFiles/FormFile.h"
#include "CodeCompletion.h"
#include "PlaceHistory.h"
#include "DebugPane.h"
#include "Document.h"
#include "FindDialog.h"
#include "FileSearch.h"
#include "Options.h"
#include "OutputPane.h"
#include "SolutionTree.h"
#include "ValueTip.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//What happens when the build was successful.
enum AFTERBUILD {
	AFTER_NOTHING = 0,
	AFTER_EXECUTE,		//Run it on its own.
	AFTER_GO,			//Debug it.
	AFTER_STEP,			//The same, and it stops at the first line.
	AFTER_CURSOR		//At the line with the cursor.
};

class MainForm : public MainFormDesign {
public:
	MainForm(void);
	virtual ~MainForm(void);
	void Start(const char *sFile);	//Opens it, or the last solution when it is empty.

protected:
	virtual void OnResize(void);
	virtual bool OnClosing(void);
	virtual bool OnKeyDown(const KEYPRESS *pKey);	//What the menus and the control with the focus did not want.
	virtual bool OnPreviewKey(const KEYPRESS *pKey);	//Before them: the keys after Ctrl+K.

private:
	//MainForm.cpp
	void PlaceControls(void);
	void UpdateState(void);
	void ShowMessage(const char *sText);	//In the status bar.
	void ShowError(const String &Text);
	void LoadSettings(void);
	void SaveSettings(void);
	void UseOptions(void);					//Everywhere, after they were changed.
	void OnBar(Component *pSender);
	void OnOutputBar(Component *pSender);
	void OnValueBar(Component *pSender);
	void OnHint(Component *pSender);
	void OnRunHint(Component *pSender);
	void OnShowProject(Component *pSender);
	void OnShowOutput(Component *pSender);
	void OnTogglePane(Component *pSender);
	void OnToggleOutput(Component *pSender);
	void OnOutputTabClicked(Component *pSender);
	void OnShowErrors(Component *pSender);
	void ShowOutputTab(OUTPUTTAB eTab);		//Goes there, or hides it when it has the focus already.
	void FocusDocument(void);
	void SecondKey(const KEYPRESS *pKey);	//Of two, after Ctrl+K.
	void OnLineNumbers(Component *pSender);
	void OnAutomatic(Component *pSender);
	void OnChecking(Component *pSender);
	void OnDescribing(Component *pSender);
	void OnWrap(Component *pSender);
	void OnWhiteSpace(Component *pSender);
	void OnOptions(Component *pSender);
	void OnViewMenu(Component *pSender);
	void OnActivated(Component *pSender);
	void OnExit(Component *pSender);
	void OnKeyHelp(Component *pSender);
	void OnAbout(Component *pSender);

	//MainFormDocuments.cpp
	Document *Current(void);				//NULL without one.
	ScintillaEditor *FocusedEditor(void);		//That of the output, or of the current document.
	EditTarget *FocusedTarget(void);		//The same, or the box in which a value is typed.
	Document *AddDocument(void);			//A new tab, selected.
	Document *OpenDocument(const String &Path, bool bQuiet = false);	//Or selects its tab. NULL, after a message, if that is not possible.
	int IndexOfPath(const String &Path);	//-1 if it is not open.
	void ShowTabText(uint uDocument);		//With a "*" when it was changed.
	bool SaveDocument(Document *pDocument, bool bAsk);	//bAsk: for the name. False if it was not saved.
	bool SaveAll(void);						//Those with a name.
	bool AskToSave(Document *pDocument);	//Before it is closed. False: do not close it.
	bool CloseDocument(uint uDocument);
	void RemoveDocument(uint uDocument);	//Closes it without a question.
	bool CloseAll(void);
	void GoTo(const String &Path, int iLine, int iColumn);
	void FindAgain(bool bOpposite);
	String FindHeader(const String &Name, bool bSystem);
	void OnTab(Component *pSender);
	void OnCloseTab(Component *pSender);
	void OnCursor(Component *pSender);
	void OnChanged(Component *pSender);
	void OnNew(Component *pSender);
	void OnOpen(Component *pSender);
	void OnFilesDropped(Component *pSender);
	void OnSave(Component *pSender);
	void OnSaveAs(Component *pSender);
	void OnSaveAll(Component *pSender);
	void OnClose(Component *pSender);
	void OnCloseAll(Component *pSender);
	void OnCloseOthers(Component *pSender);
	void OnCopyTabPath(Component *pSender);
	void OnNextTab(Component *pSender);
	void OnPreviousTab(Component *pSender);
	void OnDocumentsMenu(Component *pSender);
	void OnPickDocument(Component *pSender);
	void OnEditMenu(Component *pSender);
	void OnUndo(Component *pSender);
	void OnRedo(Component *pSender);
	void OnCut(Component *pSender);
	void OnCopy(Component *pSender);
	void OnPaste(Component *pSender);
	void OnSelectAll(Component *pSender);
	void OnCutLine(Component *pSender);
	void OnDeleteLine(Component *pSender);
	void OnDuplicate(Component *pSender);
	void OnMoveUp(Component *pSender);
	void OnMoveDown(Component *pSender);
	void CommentLines(bool bComment);
	void OnComment(Component *pSender);
	void OnUncomment(Component *pSender);
	void OnUpperCase(Component *pSender);
	void OnLowerCase(Component *pSender);
	void OnFind(Component *pSender);
	void OnFindNext(Component *pSender);
	void OnFindPrevious(Component *pSender);
	void OnFindWord(Component *pSender);
	void OnFindWordUp(Component *pSender);
	void OnReplace(Component *pSender);
	void OnFindInFiles(Component *pSender);
	void OnGoToLine(Component *pSender);
	void OnBrace(Component *pSender);
	void OnComplete(Component *pSender);
	void OnParameters(Component *pSender);
	void OnBookmark(Component *pSender);
	void OnNextBookmark(Component *pSender);
	void OnPreviousBookmark(Component *pSender);
	void OnClearBookmarks(Component *pSender);
	void OnDefinition(Component *pSender);
	void OnDeclaration(Component *pSender);
	void Locate(bool bDeclaration);
	void OnPlacesFound(Component *pSender);
	void OnNoCompletion(Component *pSender);
	HistoryPlace Here(void);
	void Leave(void);						//Before a jump: OnBack() comes back here.
	bool Return(const HistoryPlace &Place);
	void OnBack(Component *pSender);
	void OnForward(Component *pSender);
	void OnOpenHeader(Component *pSender);
	void OnCodeMenu(Component *pSender);
	void ShowMade(void);
	void CheckDisk(bool bQuiet);			//Files that another application has changed. bQuiet: only those without changes here, so without a question.
	void Follow(void);						//The tree selects the current file.

	//MainFormDesigner.cpp
	bool ShowDesign(Document *pDocument, bool bDesign);	//A .form as a form, or as text. False if the text has a mistake, which is then displayed.
	void OnShowDesign(Component *pSender);
	String SourceOfClass(const Project *pProject, const String &Base, const String &Class, const String &Name);
	void GoToClassHandler(Document *pSource, const String &Class, const String &Name);
	void OnHandlerWanted(Component *pSender);

	//MainFormProject.cpp
	void AddRecent(const String &Path);
	void ReadRecent(void);
	String UserPath(void);					//The file with what is remembered for the user, like the tabs.
	void SaveUser(void);
	void LoadUser(void);
	void LoadChoices(void);					//From the same file: the configuration and the startup project.
	void OpenFirst(void);
	Project *ProjectOf(const String &Path);	//NULL if it is in none that can be read.
	Project *CurrentProject(void);			//What the items of the menus are for. NULL without one.
	String ResourcesOf(const String &Path);	//The Resources.yaml for this form. Empty without one.
	bool OpenSolution(const String &Path);	//Or only a project.
	bool CloseSolution(void);				//False if the user does not want to.
	void ShowSolution(void);
	bool SaveProject(Project *pProject);
	bool SaveSolution(void);				//Asks for a name if there only is a project.
	void AddToSolution(const String &Path);
	String UsualLocation(void);				//For new projects.
	void MakeProject(bool bAdd);
	void OpenFormOf(int iProject);
	void RememberFiles(void);				//What the files of the solution are like now, for RefreshFiles().
	void ReloadSolution(void);
	bool ReloadProjects(void);
	void RefreshFiles(void);				//When they are others now.
	void SetStartup(int iProject);
	void EditSolution(void);
	String SelectedPath(void);				//Of the selected file, also of one that is made from another. Empty if it is none.
	static String SourceDirectory(const Project *pProject);
	String PickDirectory(void);				//For a new file. Empty without a project.
	void DeleteMade(const String &Path);
	bool MovePath(const String &From, const String &To);
	void RenameSolutionItem(const TreeItem &Item, const String &Name);
	void DeletePath(const String &Path);
	String DropPath(void);
	void OnNewProject(Component *pSender);
	void OnAddNewProject(Component *pSender);
	void OnAddProject(Component *pSender);
	void OnOpenProject(Component *pSender);
	void OnCloseProject(Component *pSender);
	void OnRecentMenu(Component *pSender);
	void OnRecent(Component *pSender);
	void OnWatch(Component *pSender);
	void OnRefresh(Component *pSender);
	void OnConfiguration(Component *pSender);
	void OnStartup(Component *pSender);
	void OnSetStartup(Component *pSender);
	void OnPaneMenu(Component *pSender);
	void OnItemActivated(Component *pSender);
	void OnOpenItem(Component *pSender);
	void OnOpenAsText(Component *pSender);
	void OnOpenProjectFile(Component *pSender);
	void OnWhyUnavailable(Component *pSender);
	void OnReloadItem(Component *pSender);
	void OnCopyPath(Component *pSender);
	void OnExplore(Component *pSender);
	void OnSearch(Component *pSender);
	void OnCollapseAll(Component *pSender);
	void OnErrorsCleared(Component *pSender);
	void OnSearchKey(Component *pSender);
	void OnSync(Component *pSender);
	void OnNewFile(Component *pSender);
	void OnNewForm(Component *pSender);
	void OnAddFile(Component *pSender);
	void OnNewFolder(Component *pSender);
	void OnExclude(Component *pSender);
	void OnRenameItem(Component *pSender);
	void OnDeleteItem(Component *pSender);
	void OnSettings(Component *pSender);
	void OnResources(Component *pSender);
	void EditResources(const String &Path);	//With the dialog. As text if there is a mistake in it.
	void MakeResources(const ResourceFile &Resources);	//Resources.h and Resources.cpp. A mistake is only displayed.
	bool MakeCode(const String &Path);		//What is made from this file, for Resources.yaml and a form. True if its header is another one now.
	void MakeAllCode(void);
	void OnDragItem(Component *pSender);
	void OnItemOver(Component *pSender);
	void OnDrop(Component *pSender);

	//MainFormBuild.cpp
	//pOnly: that project and those it needs, NULL for the solution. Option: for vdbuild. False if it did not start.
	bool Build(const Project *pOnly, const String &Option, AFTERBUILD eAfter);
	bool BuildStartup(AFTERBUILD eAfter);
	void CompileFile(const String &Path);
	void ReadErrors(const char *sText);		//Of what the build has printed.
	void ReadErrorLine(const String &Line);
	void GoToEntry(const ERRORENTRY *pEntry);
	void ReadBuild(void);
	void ReadApplication(void);
	void EndBuild(int iExitCode);
	void Run(AFTERBUILD eHow);
	bool StopApplication(bool bAsk);		//False: it still runs, and the user wants that.
	void MarkErrors(Document *pDocument);	//Of the last build, in its lines.
	bool GoToError(int iStep);				//1 is the next one, -1 the one before.
	bool IsRunning(void);
	void OnBuildMenu(Component *pSender);
	void OnCompile(Component *pSender);
	void OnBuild(Component *pSender);
	void OnRebuild(Component *pSender);
	void OnClean(Component *pSender);
	void OnBuildProject(Component *pSender);
	void OnRebuildProject(Component *pSender);
	void OnCleanProject(Component *pSender);
	void OnCompileItem(Component *pSender);
	void OnErrorEntry(Component *pSender);
	void OnStopBuild(Component *pSender);
	void OnExecute(Component *pSender);
	void OnStop(Component *pSender);
	void OnNextError(Component *pSender);
	void OnPreviousError(Component *pSender);
	void OnOutputLine(Component *pSender);
	void OnTimer(Component *pSender);

	//MainFormDebug.cpp
	void Debug(AFTERBUILD eStart, DEBUGOPERATION eOperation);
	bool PrepareDebugger(const String &Path, AFTERBUILD eStart);
	void HasContinued(void);
	void ShowDebugState(void);
	void StopDebugger(void);
	void PollDebugger(void);
	void ClearPlace(void);
	void ShowPlace(void);
	void ReadBreakpoints(Document *pDocument);
	void ShowBreakpoints(Document *pDocument);
	void MoveBreakpoints(const String &From, const String &To);
	void ToggleBreakpoint(int iLine);
	void OnFrameChosen(Component *pSender);
	void OnMarkClicked(Component *pSender);
	void OnBreakpoint(Component *pSender);
	void OnClearBreakpoints(Component *pSender);
	void OnGo(Component *pSender);
	void OnStepInto(Component *pSender);
	void OnStepOver(Component *pSender);
	void OnStepOut(Component *pSender);
	void OnRunToCursor(Component *pSender);
	void OnBreak(Component *pSender);
	void OnRestart(Component *pSender);
	void OnShowPlace(Component *pSender);
	void OnQuickWatch(Component *pSender);
	void OnMouseRested(Component *pSender);
	bool ShowValueAtMouse(void);		//False if there is none.
	void OnTipValue(Component *pSender);

	Solution Work;							//What is open. A project alone is a solution without a file.
	bool bFilling;							//The lists and tabs are not changed by the user now.
	bool bSecondKey;						//Ctrl+K was pressed.
	uint uDiskChanges;						//FileSystem::GetChanges() when the files were read.
	List<ui64> ProjectTimes;				//When the files of the projects were written.
	ui64 uSolutionTime;
	String SolutionNames;					//What is next to the .vdsln file.
	PlaceHistory History;					//Where the cursor was before a jump.
	String CursorProblem;			//In the status bar, because the cursor is in it.
	CodeCompletion Completion;
	String WhyNoCompletion;			//What the output has about that. Empty for nothing.
	List<String> Recent;
	List<Document *> Documents;				//In the order of the tabs.
	uint uUntitled;							//For their names.
	FINDSETTINGS FindWhat;
	FileSearch Search;
	bool bMadeShown;						//The status bar has the text of ShowMade().
	bool bBusy;								//A message is open: it does not ask twice.

	PipedProcess *pBuild;					//vdbuild, NULL when there is none.
	AFTERBUILD eAfterBuild;
	String BuildLine;						//What it has printed of a line that has no end yet.
	List<String> BuildNames;				//The projects, by the numbers that it prints before their lines.
	String RunningName;						//The file name of the application that was started last.
	PipedProcess *pApplication;				//What F5 started, with its text in the output.
	uint uConsoleId;						//Or the form that a console application runs in, 0 for none.
	bool bDebugged;							//One of these two was started for the debugger.
	Debugger Target;
	int iErrorLine;							//Of what was found, -1 before the first.

	int iPaneWidth;
	int iOutputHeight;
	int iValueWidth;
	bool bValues;
	bool bPane;								//False while the pane at the left is collapsed,
	bool bOutput;							//and the one at the bottom, of which the tabs stay.
	bool bOpenedToDebug;					//The bottom was collapsed before the debugger started.
	Options Chosen;
	ValueTip Tip;							//What the mouse rests on, while the application is stopped.

	//The items that are not always possible.
	List<MenuItem *> CodeItems;				//Those that need a document.
	List<MenuItem *> ProjectItems;			//Those that need a project.
	List<MenuItem *> SolutionItems;			//Those that only need a solution.
	List<MenuItem *> BuildItems;			//Those that need one, while nothing is built.
	List<MenuItem *> BuildProjectItems;		//The same with a project.
	List<MenuItem *> StepItems;				//Those that go on, or start it.
	List<MenuItem *> StoppedItems;			//Those that need a stopped application.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
