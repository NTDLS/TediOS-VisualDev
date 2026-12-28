////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODECOMPLETION_H_
#define _VISUALDEV_CODECOMPLETION_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeCompletion: the list of what can be at the cursor, while the user types. It asks clangd (see CodeServer.h), and the editor displays the answer:

        this->Completion.SetSolution(&this->Work);
        this->Completion.Add(pDocument);		//When it gets a tab.
        this->Completion.Show(pDocument);		//The tab is the current one, or it has another file now.
        this->Completion.Remove(pDocument);

    Typing never waits for it. An answer that comes when the cursor has moved on is not used.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "CodeServer.h"
#include "Document.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class CodeCompletion {
public:
	CodeCompletion(void);

	void SetSolution(const Solution *pSolution) { this->pSolution = pSolution; this->Server.SetSolution(pSolution); }	//A file has the settings of its project.
	void Add(Document *pDocument);
	void Remove(Document *pDocument);
	void Show(Document *pDocument);		//NULL for none. clangd reads it soon after that, so that the first list does not have to wait.
	void Restart(void);					//A project has other settings, or the solution is another one.

	void SetAutomatic(bool bOn);		//Without it, there only is a list after Ask(). Without all three, clangd does not run before that.
	bool Automatic(void) const { return this->bAutomatic; }
	void SetChecking(bool bOn);			//Squiggles under what is wrong, in all files that clangd knows.
	bool Checking(void) const { return this->bChecking; }
	void SetDescribing(bool bOn);		//What a name is, while the mouse rests on it.
	bool Describing(void) const { return this->bDescribing; }
	bool IsNameAtMouse(void);			//The mouse rests on a word of the code, and not of a comment or a string.
	void DescribeAtMouse(void);			//Displays that, after MouseRested of the editor.
	void CancelDescribe(void);			//Something else is displayed there.
	void Recheck(void);					//Files that are not open can have changed.
	//Now, at the cursor. If only one thing fits, it is put in without a list. False with the reason if that is not possible.
	bool Ask(String *pWhy);
	//Displays the parameters of the function that is called at the cursor, in a hint. That also happens while they are typed.
	bool AskParameters(String *pWhy);

	//Looks for the definition of the name at the cursor, or its declaration. Then PlacesFound comes, with Places(). There are none if there is no such
	//	name. False with the reason if it can not look.
	bool Locate(bool bDeclaration, String *pWhy);
	EventHandler PlacesFound;

	bool CanAsk(String *pWhy) const;	//False with the reason: another language, or clangd is not installed.
	const String &WhyNot(void) const { return this->Server.WhyNot(); }	//Why clangd did not start.
	EventHandler Impossible;			//A name was typed that could not be completed, because clangd is not there or did not start.
	const List<CodePlace> &Places(void) const { return this->FoundPlaces; }
	bool WentOn(void) const { return this->bWentOn; }		//The cursor or the text is not the same any more: there is nowhere to go.
	const String &PlaceName(void) const { return this->FoundName; }			//What was at the cursor. It can be empty.
	String LineOf(const CodePlace &Place);		//Its text, also when the file is not open.

private:
	CodeCompletion(const CodeCompletion &);
	CodeCompletion &operator=(const CodeCompletion &);

	bool Tell(void);					//clangd gets the text as it is now, and what is not saved in the other tabs.
	bool Tell(Document *pDocument);
	bool AskServer(char cTyped);
	void Forget(void);					//The question, not the list.
	void DisplayItems(void);
	bool PutIn(const CodeItem &Item);	//False if it does not fit what was typed.
	String Entered(void);				//The part of a word before the cursor.
	bool IsInInclude(void);				//The line is an #include.
	bool IsInText(void);				//The cursor is in a comment, a string or a number.
	static bool IsTextStyle(long iStyle);
	bool IsAfterMember(void);			//A "." or "->" or "::" is before the word.
	static bool IsCode(Document *pDocument);

	//The parameters, in CodeParameters.cpp:
	bool AskForHint(void);
	void HideHint(void);
	void DisplayHint(void);
	long FindCall(char cOpen);			//Where the name before the "(" is that the cursor is in. The cursor if there is none.
	void OnParametersFound(Component *pSender);
	void OnCursorMoved(Component *pSender);
	void OnHintStep(Component *pSender);
	void OnHintClicked(Component *pSender);
	void SelectSignature(int iDirection);

	//The definitions, in CodeDefinition.cpp:
	void AskPlaces(void);
	void OnPlacesFound(Component *pSender);
	bool SearchFiles(void);
	bool TellFile(const String &Path);
	void SearchedFile(const String &Path);
	void EndSearch(void);
	bool IsAt(const CodePlace &Place, const String &Name);
	Document *DocumentOf(const String &Path);

	//The descriptions, in CodeHover.cpp:
	void OnDescribed(Component *pSender);

	//The problems, in CodeProblems.cpp:
	void OnProblemsFound(Component *pSender);
	static void DisplayProblem(CodeEditor *pEditor, const CodeProblem &Problem);

	void WaitForIdle(void);
	void OnCompleted(Component *pSender);
	void OnTyped(Component *pSender);
	void OnChanged(Component *pSender);
	void OnChosen(Component *pSender);
	void OnIdle(Component *pSender);

	CodeServer Server;
	Document *pCurrent;
	List<Document *> Documents;
	bool bAutomatic;
	bool bChecking;
	bool bDescribing;
	bool bRecheck;						//With the next Tell().
	uint uQuestion;						//The one whose answer is wanted, 0 for none.
	long iAskedAt;						//Where the cursor was.
	bool bAskedByUser;					//With Ask().
	bool bNothingFits;					//The list was closed because of the last letter: Backspace opens it again.
	List<CodeItem> Items;				//In the list.
	uint uHintQuestion;					//The same as uQuestion, for the parameters.
	char cHintTyped;					//The last character, until the cursor has moved.
	List<CodeSignature> Signatures;		//The functions with this name.
	int iSignature;						//The one in the hint.
	int iParameter;
	String Selected;					//The text of the one that the user selected with the arrow keys.
	uint uDescribeQuestion;				//The same as uQuestion, for the description.
	uint uPlaceQuestion;				//The same as uQuestion, for the places.
	bool bDeclaration;
	bool bWentOn;
	bool bSearched;						//The other files have been told for this one.
	Document *pAskedIn;
	long iPlaceAskedAt;
	uint uPlaceChanges;					//Changes() of the document at that time.
	List<String> SearchedFiles;			//That clangd was only told to find the definition.
	uint uFilesToRead;					//How many of them it still reads.
	List<CodePlace> FoundPlaces;
	String FoundName;
	const Solution *pSolution;
	Timer Idle;							//When it gets the text, if nobody asks before that.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
