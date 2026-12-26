////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODESERVER_H_
#define _VISUALDEV_CODESERVER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeServer: clangd, which knows C and C++ like a compiler. It runs next to Visual Dev, and gets the text of the files as they are in the editor:

        this->Server.Completed.Add(this, &CodeCompletion::OnCompleted);
        if(this->Server.Tell(Path, eKind, uVersion, pText, uLength))
        {
            this->uQuestion = this->Server.Complete(Path, iLine, iColumn, '.');
        }

    Nothing here waits for an answer: Completed is raised when it is there. It starts clangd when it is needed, and again when it has crashed.
    A line and a column are from 0, and the column is a byte. That is the same for clangd: it counts in units of UTF-16, and each character of code page 437 is one.
    See Documentation/Libraries/Clangd.md.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"
#include "Common/Text/Text.h"
#include "Common/Text/TextBuffer.h"

#include "../../Project/Project.h"

#include "CodeDescription.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//What an item is, as the Language Server Protocol numbers them.
enum CODEKIND {
	CODEKIND_TEXT = 1,
	CODEKIND_METHOD = 2,
	CODEKIND_FUNCTION = 3,
	CODEKIND_CONSTRUCTOR = 4,
	CODEKIND_FIELD = 5,
	CODEKIND_VARIABLE = 6,
	CODEKIND_CLASS = 7,
	CODEKIND_INTERFACE = 8,
	CODEKIND_MODULE = 9,
	CODEKIND_PROPERTY = 10,
	CODEKIND_VALUE = 12,
	CODEKIND_ENUM = 13,
	CODEKIND_KEYWORD = 14,
	CODEKIND_FILE = 17,
	CODEKIND_REFERENCE = 18,
	CODEKIND_DIRECTORY = 19,
	CODEKIND_ENUMMEMBER = 20,
	CODEKIND_CONSTANT = 21,
	CODEKIND_STRUCT = 22,
	CODEKIND_TYPEPARAMETER = 25
};

//Something that can be at the cursor.
class CodeItem {
public:
	CodeItem(void) : iKind(0), iLine(0), iColumn(0) { }

	String Name;
	String Detail;		//The type and the parameters.
	String NewText;		//Replaces what is from the place below to the cursor. It can start with the "->" that a "." should have been.
	int iKind;			//CODEKIND
	int iLine;
	int iColumn;
};

//A function that is called at the cursor, with its parameters.
class CodeSignature {
public:
	class Range {
	public:
		Range(void) : iStart(0), iLength(0) { }
		int iStart;
		int iLength;
	};

	String Text;				//"void SetText(const char *sText)"
	int iName;					//Where the name starts in it.
	String Note;				//The comment of the function, if it has one that clangd knows.
	List<Range> Parameters;		//Where they are in Text.

	CodeSignature(void) : iName(0) { }
};

//Something that is wrong in a file.
class CodeProblem {
public:
	CodeProblem(void) : bError(false), iLine(0), iColumn(0), iEndLine(0), iEndColumn(0) { }

	bool bError;		//A warning otherwise.
	String Text;
	String Note;		//More about it, like where something else with this name is. It can have several lines, or be empty.
	int iLine;
	int iColumn;
	int iEndLine;		//The place after it. It can be the same as the start.
	int iEndColumn;
};

//Where something is.
class CodePlace {
public:
	CodePlace(void) : iLine(0), iColumn(0) { }

	String Path;		//Complete.
	int iLine;
	int iColumn;
};

class CodeServer {
public:
	CodeServer(void);
	~CodeServer(void);

	static bool IsInstalled(void);
	void SetProject(const Project *pProject) { this->pProject = pProject; }	//Its settings are for the files in it. It can change until Tell().
	void Stop(void);		//Forgets everything. The next Tell() starts it again.

	//The text of a file, which does not have to be on the disk. Nothing happens if it has this uVersion already. False if clangd is not there.
	bool Tell(const String &Path, FILEKIND eKind, uint uVersion, const char *pText, uint uLength);
	void Forget(const String &Path);	//It was closed.
	void Recheck(const String &Path);	//Other files have changed: looks for problems again, in all files that need it.

	//What can be at a place in a file that it was told. cTyped: the character that asks for it, like '.', or 0. Returns the number of the question. Only
	//	the last one gets an answer.
	uint Complete(const String &Path, int iLine, int iColumn, char cTyped);
	void Cancel(void);					//The answer does not matter any more.
	//The same for the parameters of the call that the place is in. Both can be asked at the same time.
	uint AskParameters(const String &Path, int iLine, int iColumn);
	void CancelParameters(void);

	EventHandler Completed;				//Answered() has the number of the question, and Items() what clangd said.
	uint Answered(void) const { return this->uAnswered; }
	const List<CodeItem> &Items(void) const { return this->Found; }	//The best ones first.

	EventHandler ParametersFound;		//The same, with Signatures(). There are none if the place is in no call.
	const List<CodeSignature> &Signatures(void) const { return this->Calls; }
	int Parameter(void) const { return this->iParameter; }			//The one that the place is in, from 0.

	//Where the name at a place is defined, or with bDeclaration declared. The definition of a definition is its declaration.
	//	clangd only knows what is in the files that it was told, and in their headers.
	uint Locate(const String &Path, int iLine, int iColumn, bool bDeclaration);
	void CancelLocate(void);
	EventHandler PlacesFound;			//Answered(), with these:
	const List<CodePlace> &Places(void) const { return this->Located; }
	const String &SymbolName(void) const { return this->Symbol; }		//Empty if it is something else, like an #include.
	const String &SymbolContainer(void) const { return this->Container; }	//The class that it is in: "MainForm", or "Namespace::MainForm".
	bool IsOnlyDeclared(void) const { return this->bOnlyDeclared; }		//The file and its headers do not have the definition.
	const CodePlace &Declaration(void) const { return this->Declared; }

	//What the name at a place is.
	uint Describe(const String &Path, int iLine, int iColumn);
	void CancelDescribe(void) { this->CancelQuestion(&this->uDescribeAsked); }
	EventHandler Described;				//Answered(), with Description(). Its Text is empty if there is nothing.
	const CodeDescription &Description(void) const { return this->About; }

	//What is wrong in a file, some time after each Tell(). It comes without a question, and also when nothing is wrong any more.
	EventHandler ProblemsFound;
	const String &ProblemPath(void) const { return this->WrongPath; }	//As it was in Tell().
	uint ProblemVersion(void) const { return this->uWrongVersion; }		//The uVersion of the text.
	const List<CodeProblem> &Problems(void) const { return this->Wrong; }

private:
	CodeServer(const CodeServer &);
	CodeServer &operator=(const CodeServer &);

	class OpenFile {
	public:
		OpenFile(void) : uVersion(0) { }
		String Path;
		uint uVersion;
	};

	bool Start(void);
	void HasEnded(void);
	void Send(const TextBuffer &Message);
	void AddCommand(TextBuffer *pOut, const String &Path, FILEKIND eKind) const;
	bool IsInProject(const String &Path) const;
	int IndexOfFile(const String &Path) const;	//-1 if it was not told.
	void OnPoll(Component *pSender);
	bool ReadMessage(void);						//False if there is no complete one.
	void Handle(const char *pText, uint uLength);
	void ReadItems(const DataNode *pItems);
	void ReadSignatures(const DataNode *pSignatures);
	void ReadProblems(const DataNode *pProblems);
	void ReadSymbol(const DataNode *pSymbol);
	static bool ReadPlace(const DataNode *pPlace, CodePlace *pOut);
	uint Ask(const char *sMethod, const String &Path, int iLine, int iColumn, char cTyped);
	void CancelQuestion(uint *puAsked);

	const Project *pProject;
	String Development;				//The directory with the SDK.
	PipedProcess *pProcess;			//NULL if it does not run.
	ProcessInput *pInput;
	bool bReady;					//It has answered the first message. Before that it gets no other.
	TextBuffer Waiting;				//What it gets then.
	TextBuffer Received;
	List<OpenFile> Files;
	uint uQuestion;					//The last number that was used.
	uint uAsked;					//The question that waits for an answer, 0 for none.
	uint uParametersAsked;			//The same, of AskParameters().
	uint uSymbolAsked;				//Locate() asks two: this one is about the name, and is answered first.
	uint uLocateAsked;
	uint uDescribeAsked;
	uint uAnswered;
	uint uCrashes;					//Since the last answer.
	List<CodeItem> Found;
	List<CodeSignature> Calls;
	int iParameter;
	List<CodePlace> Located;
	String Symbol;
	String Container;
	bool bOnlyDeclared;
	CodePlace Declared;
	CodeDescription About;
	List<CodeProblem> Wrong;
	String WrongPath;
	uint uWrongVersion;
	Timer Poll;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
