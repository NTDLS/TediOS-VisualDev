////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODECOMPLETION_CPP_
#define _VISUALDEV_CODECOMPLETION_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeCompletion, see CodeCompletion.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"
#include "Common/Scintilla/Original/lexilla/include/SciLexer.h"

#include "Resources.h"
#include "CodeCompletion.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define IDLE_TIME			500				//Milliseconds without a key.
#define MAX_TEXT_LENGTH		(4 * 1024 * 1024)	//Of a file. A larger one would take too long with each key.
#define MAX_DETAIL			56				//Characters.
#define MEMBER_KEYS			"(.;,)["		//They choose what is selected, but only after a "." or "->": elsewhere the word can be a new name.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static const Image *PictureOf(int iKind)
{
	switch(iKind)
	{
		case CODEKIND_METHOD:
		case CODEKIND_FUNCTION:
		case CODEKIND_CONSTRUCTOR:	return Resources::FunctionsKind.GetImage();
		case CODEKIND_FIELD:
		case CODEKIND_PROPERTY:
		case CODEKIND_VARIABLE:
		case CODEKIND_VALUE:
		case CODEKIND_REFERENCE:	return Resources::BoxKind.GetImage();
		case CODEKIND_CLASS:
		case CODEKIND_STRUCT:
		case CODEKIND_INTERFACE:
		case CODEKIND_TYPEPARAMETER:	return Resources::CubesKind.GetImage();
		case CODEKIND_MODULE:		return Resources::CodesKind.GetImage();
		case CODEKIND_ENUM:
		case CODEKIND_ENUMMEMBER:	return Resources::PropertiesKind.GetImage();
		case CODEKIND_CONSTANT:		return Resources::NumberFormatsKind.GetImage();
		case CODEKIND_FILE:			return Resources::CodeFileKind.GetImage();
		case CODEKIND_DIRECTORY:	return Resources::FolderKind.GetImage();
		default:					return Resources::TextKind.GetImage();
	}
}

//All of the typed characters are in the name, in this order. That is also how clangd finds them.
static bool Fits(const String &Typed, const String &Name)
{
	const char *sTyped = Typed.Text();
	for(const char *sName = Name.Text(); *sName && *sTyped; sName++)
	{
		sTyped += (ToLower(*sName) == ToLower(*sTyped)) ? 1 : 0;
	}
	return !*sTyped;
}

//bStarts: the name must start with it.
static bool IsMeant(const String &Typed, const String &Name, bool bStarts)
{
	return bStarts ? Typed.Length() <= Name.Length() && Name.Start(Typed.Length()).IsSameName(Typed.Text()) : Fits(Typed, Name);
}

//For clangd, "SetTextAlign" can be better than "SetText" after "SetTe". But a name that others start with is hard to get when it is not the first one.
static void PreferShorter(List<CodeItem> *pItems, const String &Typed)
{
	uint uBest = 0;
	for(uint uItem = 1; uItem < pItems->Count() && !Typed.IsEmpty(); uItem++)
	{
		if((*pItems)[uItem].Name.Length() < (*pItems)[uBest].Name.Length() && IsMeant(Typed, (*pItems)[uItem].Name, true)
			&& (*pItems)[uBest].Name.Start((*pItems)[uItem].Name.Length()).Is((*pItems)[uItem].Name.Text()))
		{
			uBest = uItem;
		}
	}
	const CodeItem Best = uBest ? (*pItems)[uBest] : CodeItem();
	for(uint uItem = uBest; uItem > 0; uItem--)
	{
		(*pItems)[uItem] = (*pItems)[uItem - 1];
	}
	if(uBest)
	{
		(*pItems)[0] = Best;
	}
}

CodeCompletion::CodeCompletion(void)
{
	this->pCurrent = NULL;
	this->bAutomatic = true;
	this->bChecking = true;
	this->bDescribing = true;
	this->bRecheck = false;
	this->uQuestion = 0;
	this->iAskedAt = 0;
	this->bAskedByUser = false;
	this->bNothingFits = false;
	this->uHintQuestion = 0;
	this->cHintTyped = '\0';
	this->iSignature = 0;
	this->iParameter = 0;
	this->uDescribeQuestion = 0;
	this->uPlaceQuestion = 0;
	this->bDeclaration = false;
	this->bWentOn = false;
	this->bSearched = false;
	this->pAskedIn = NULL;
	this->iPlaceAskedAt = 0;
	this->uPlaceChanges = 0;
	this->uFilesToRead = 0;
	this->pSolution = NULL;
	this->Idle.SetInterval(IDLE_TIME);
	this->Idle.Tick.Add(this, &CodeCompletion::OnIdle);
	this->Server.Completed.Add(this, &CodeCompletion::OnCompleted);
	this->Server.ParametersFound.Add(this, &CodeCompletion::OnParametersFound);
	this->Server.PlacesFound.Add(this, &CodeCompletion::OnPlacesFound);
	this->Server.Described.Add(this, &CodeCompletion::OnDescribed);
	this->Server.ProblemsFound.Add(this, &CodeCompletion::OnProblemsFound);
}

void CodeCompletion::Add(Document *pDocument)
{
	this->Documents.Add(pDocument);
	pDocument->Editor.Typed.Add(this, &CodeCompletion::OnTyped);
	pDocument->Editor.Changed.Add(this, &CodeCompletion::OnChanged);
	pDocument->Editor.Chosen.Add(this, &CodeCompletion::OnChosen);
	pDocument->Editor.CursorMoved.Add(this, &CodeCompletion::OnCursorMoved);
	pDocument->Editor.HintStep.Add(this, &CodeCompletion::OnHintStep);
	pDocument->Editor.HintClicked.Add(this, &CodeCompletion::OnHintClicked);
}

void CodeCompletion::Remove(Document *pDocument)
{
	if(pDocument == this->pCurrent)
	{
		this->Show(NULL);
	}
	this->pAskedIn = (pDocument == this->pAskedIn) ? NULL : this->pAskedIn;
	List<Document *> Rest;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument] != pDocument)
		{
			Rest.Add(this->Documents[uDocument]);
		}
	}
	this->Documents = Rest;
	if(!pDocument->ServerPath.IsEmpty())
	{
		this->Server.Forget(pDocument->ServerPath);
	}
}

void CodeCompletion::Show(Document *pDocument)
{
	if(pDocument != this->pCurrent)
	{
		this->Forget();
		this->HideHint();
		this->CancelDescribe();
		this->bRecheck = true; //A header of it can have been changed in the other tab.
	}
	this->pCurrent = pDocument;
	this->WaitForIdle();
}

//clangd gets the text when no key was pressed for some time.
void CodeCompletion::WaitForIdle(void)
{
	this->Idle.Stop();
	if(this->pCurrent && (this->bAutomatic || this->bChecking || this->bDescribing))
	{
		this->Idle.Start();
	}
}

void CodeCompletion::Restart(void)
{
	this->Forget();
	this->HideHint();
	this->pAskedIn = NULL;
	this->EndSearch();
	this->Server.Stop();
	this->Show(this->pCurrent);
}

void CodeCompletion::SetAutomatic(bool bOn)
{
	this->bAutomatic = bOn;
	if(!bOn && !this->bChecking && !this->bDescribing)
	{
		this->Restart();
	}
	this->Show(this->pCurrent);
}

void CodeCompletion::Forget(void)
{
	this->uQuestion = 0;
	this->bAskedByUser = false;
	this->bNothingFits = false;
	this->Server.Cancel();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Where the cursor is.

//A new file is C++ until it has a name.
bool CodeCompletion::IsCode(Document *pDocument)
{
	const FILEKIND eKind = Project::KindOf(pDocument->Path());
	return !pDocument->Name().IsEmpty() && (pDocument->Path().IsEmpty() || eKind == FILEKIND_CPP || eKind == FILEKIND_C || eKind == FILEKIND_HEADER
		|| IndexOf(pDocument->Name().Text(), '.') < 0);
}

String CodeCompletion::Entered(void)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iCursor = pEditor->CursorPosition();
	const long iStart = pEditor->Send(SCI_WORDSTARTPOSITION, iCursor, true);
	const char *pText = (iStart < iCursor) ? (const char *)pEditor->Send(SCI_GETRANGEPOINTER, iStart, iCursor - iStart) : NULL;
	return pText ? String(pText, (uint)(iCursor - iStart)) : String();
}

bool CodeCompletion::IsInInclude(void)
{
	const String Line = CodeEditor::LineText(&this->pCurrent->Editor, this->pCurrent->Editor.CursorLine());
	const char *sText = Line.Text();
	while(*sText == ' ' || *sText == '\t')
	{
		sText++;
	}
	if(*sText++ != '#')
	{
		return false;
	}
	while(*sText == ' ' || *sText == '\t')
	{
		sText++;
	}
	return strncmp(sText, "include", 7) == 0 && (IndexOf(sText, '"') >= 0 || IndexOf(sText, '<') >= 0);
}

bool CodeCompletion::IsInText(void)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iCursor = pEditor->CursorPosition();
	if(iCursor == 0)
	{
		return false;
	}
	//What was just typed has no style yet.
	const long iStyled = pEditor->Send(SCI_GETENDSTYLED);
	if(iStyled < iCursor)
	{
		pEditor->Send(SCI_COLOURISE, iStyled, iCursor);
	}
	return IsTextStyle(pEditor->Send(SCI_GETSTYLEAT, iCursor - 1));
}

bool CodeCompletion::IsTextStyle(long iStyle)
{
	switch(iStyle)
	{
		case SCE_C_COMMENT:
		case SCE_C_COMMENTLINE:
		case SCE_C_COMMENTDOC:
		case SCE_C_COMMENTLINEDOC:
		case SCE_C_COMMENTDOCKEYWORD:
		case SCE_C_COMMENTDOCKEYWORDERROR:
		case SCE_C_PREPROCESSORCOMMENT:
		case SCE_C_PREPROCESSORCOMMENTDOC:
		case SCE_C_NUMBER:
		case SCE_C_STRING:
		case SCE_C_STRINGEOL:
		case SCE_C_STRINGRAW:
		case SCE_C_CHARACTER:
			return true;
	}
	return false;
}

bool CodeCompletion::IsAfterMember(void)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iStart = pEditor->CursorPosition() - this->Entered().Length();
	const char cLast = (iStart > 0) ? (char)pEditor->Send(SCI_GETCHARAT, iStart - 1) : '\0';
	const char cBefore = (iStart > 1) ? (char)pEditor->Send(SCI_GETCHARAT, iStart - 2) : '\0';
	return cLast == '.' || (cLast == '>' && cBefore == '-') || (cLast == ':' && cBefore == ':');
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Asking.

bool CodeCompletion::Tell(void)
{
	this->Idle.Stop();
	if(!IsCode(this->pCurrent))
	{
		return false;
	}
	//The headers come first: clangd reads them for this one.
	bool bOthers = this->bRecheck;
	this->bRecheck = false;
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		Document *pOther = this->Documents[uDocument];
		if(pOther != this->pCurrent && !pOther->Path().IsEmpty() && (pOther->Editor.IsModified() || !pOther->ServerPath.IsEmpty()))
		{
			bOthers = bOthers || pOther->uToldChanges != pOther->Changes();
			(void)this->Tell(pOther);
		}
	}
	if(!this->Tell(this->pCurrent))
	{
		return false;
	}
	if(bOthers && this->bChecking)
	{
		this->Server.Recheck(this->pCurrent->ServerPath);
	}
	return true;
}

bool CodeCompletion::Tell(Document *pDocument)
{
	CodeEditor *pEditor = &pDocument->Editor;
	if(!IsCode(pDocument) || pEditor->Length() > MAX_TEXT_LENGTH)
	{
		return false;
	}
	String Path = pDocument->Path();
	if(Path.IsEmpty())
	{
		//clangd wants a path, but the file does not have to be there.
		char sFull[APPLICATION_MAX_PATH];
		if(!FullPath((pDocument->Name() + ".cpp").Text(), sFull))
		{
			return false;
		}
		Path = sFull;
	}
	if(!pDocument->ServerPath.IsEmpty() && !pDocument->ServerPath.IsSameName(Path.Text()))
	{
		this->Server.Forget(pDocument->ServerPath); //It was saved with another name.
	}
	pDocument->ServerPath = Path;
	pDocument->uToldChanges = pDocument->Changes();
	const char *pText = (const char *)pEditor->Send(SCI_GETCHARACTERPOINTER);
	return pText && this->Server.Tell(Path, Project::KindOf(Path), pDocument->Changes(), pText, (uint)pEditor->Length());
}

bool CodeCompletion::AskServer(char cTyped)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	if(!this->Tell())
	{
		return false;
	}
	const long iCursor = pEditor->CursorPosition();
	const int iLine = pEditor->CursorLine();
	this->bNothingFits = false;
	this->iAskedAt = iCursor;
	this->uQuestion = this->Server.Complete(this->pCurrent->ServerPath, iLine, (int)(iCursor - pEditor->Send(SCI_POSITIONFROMLINE, iLine)), cTyped);
	return true;
}

bool CodeCompletion::CanAsk(String *pWhy) const
{
	if(!this->pCurrent || !IsCode(this->pCurrent))
	{
		*pWhy = "This only works in C and C++.";
		return false;
	}
	if(!CodeServer::IsInstalled())
	{
		*pWhy = "Code can not be completed: clangd is not installed in \\Development\\Compilers\\clang.";
		return false;
	}
	return true;
}

bool CodeCompletion::Ask(String *pWhy)
{
	if(!this->CanAsk(pWhy))
	{
		return false;
	}
	if(this->pCurrent->Editor.ReadOnly() || this->pCurrent->Editor.Send(SCI_GETSELECTIONS) > 1)
	{
		return true;
	}
	this->pCurrent->Editor.HideChoices();
	if(!this->AskServer('\0'))
	{
		*pWhy = "clangd could not be started.";
		return false;
	}
	this->bAskedByUser = true;
	return true;
}

//The key is in the text already, and has closed the list if it can not be in a name.
void CodeCompletion::OnTyped(Component *pSender)
{
	if(!this->pCurrent || pSender != &this->pCurrent->Editor || !IsCode(this->pCurrent))
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const char cTyped = pEditor->TypedCharacter();
	this->cHintTyped = cTyped; //For OnCursorMoved(), which comes after this.
	const bool bWord = TextDocument::IsWordChar(cTyped);
	const bool bList = pEditor->HasChoices();
	this->bAskedByUser = this->bAskedByUser && bWord;
	if(!(this->bAutomatic || bList || this->bAskedByUser) || pEditor->Send(SCI_GETSELECTIONS) > 1)
	{
		return;
	}
	char cAsks = '\0';
	bool bAsk;
	if(this->IsInInclude())
	{
		cAsks = (cTyped == '"' || cTyped == '<' || cTyped == '/') ? cTyped : '\0';
		bAsk = bWord || cAsks;
	}
	else{
		const String Word = this->Entered();
		cAsks = (!bWord && IndexOf(".>:", cTyped) >= 0 && this->IsAfterMember()) ? cTyped : '\0';
		bAsk = (cAsks || (bWord && !(Word.Text()[0] >= '0' && Word.Text()[0] <= '9'))) && !this->IsInText();
	}
	if(bAsk)
	{
		const bool bByUser = this->bAskedByUser;
		if(!this->AskServer(cAsks))
		{
			this->Impossible.Raise(NULL);
		}
		this->bAskedByUser = bByUser;
	}
	else{
		pEditor->HideChoices();
		this->Forget();
	}
}

void CodeCompletion::OnChanged(Component *pSender)
{
	if(!this->pCurrent || pSender != &this->pCurrent->Editor)
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	if(!pEditor->TypedCharacter())
	{
		//With a list, this is the Backspace key.
		const bool bList = pEditor->HasChoices();
		const bool bAgain = bList || this->bNothingFits;
		this->Forget();
		if(bAgain && (this->IsAfterMember() || !this->Entered().IsEmpty() || this->IsInInclude()))
		{
			(void)this->AskServer('\0');
		}
		else if(bList)
		{
			pEditor->HideChoices();
		}
	}
	this->WaitForIdle();
}

void CodeCompletion::OnIdle(Component *pSender)
{
	this->Idle.Stop();
	if(this->pCurrent)
	{
		(void)this->Tell();
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The answer.

void CodeCompletion::OnCompleted(Component *pSender)
{
	if(this->pCurrent && this->uQuestion && this->Server.Answered() == this->uQuestion)
	{
		this->uQuestion = 0;
		CodeEditor *pEditor = &this->pCurrent->Editor;
		if(pEditor->Focused() && pEditor->CursorPosition() == this->iAskedAt && !pEditor->HasSelection())
		{
			this->Items = this->Server.Items();
			this->DisplayItems();
		}
		this->bAskedByUser = false;
	}
}

void CodeCompletion::DisplayItems(void)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const String Word = this->Entered();
	if(this->Items.Count() == 1 && this->bAskedByUser && !Word.IsEmpty())
	{
		pEditor->HideChoices();
		(void)this->PutIn(this->Items[0]);
		return;
	}
	this->bNothingFits = !this->Items.Count() && pEditor->HasChoices();
	//A list that only has what is there already is in the way.
	if(!this->Items.Count() || (this->Items.Count() == 1 && Word.Is(this->Items[0].Name.Text())))
	{
		pEditor->HideChoices();
		return;
	}
	PreferShorter(&this->Items, Word);
	List<String> Details;
	List<EDITORCHOICE> Choices;
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		const String &Detail = this->Items[uItem].Detail;
		Details.Add((Detail.Length() > MAX_DETAIL) ? Detail.Start(MAX_DETAIL - 3) + "..." : Detail);
	}
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		EDITORCHOICE New;
		New.sText = this->Items[uItem].Name.Text();
		New.sDetail = Details[uItem].IsEmpty() ? NULL : Details[uItem].Text();
		New.pImage = PictureOf(this->Items[uItem].iKind);
		Choices.Add(New);
	}
	pEditor->SetChoiceKeys((!this->IsInInclude() && this->IsAfterMember()) ? MEMBER_KEYS : "");
	pEditor->ShowChoices(&Choices[0], (int)Choices.Count(), (int)Word.Length());
}

void CodeCompletion::OnChosen(Component *pSender)
{
	if(!this->pCurrent || pSender != &this->pCurrent->Editor)
	{
		return;
	}
	CodeEditor *pEditor = &this->pCurrent->Editor;
	//A key of SetChoiceKeys() is mostly typed for itself: only what starts with the word is what was meant.
	const String Word = this->Entered();
	const bool bStarts = pEditor->ChoiceKey() != '\0';
	int iChoice = pEditor->Choice();
	if(iChoice < 0 || iChoice >= (int)this->Items.Count() || (bStarts && Word.IsEmpty()))
	{
		return;
	}
	if(!IsMeant(Word, this->Items[iChoice].Name, bStarts))
	{
		//Typed faster than clangd answers: the list is still the one of the letter before.
		for(iChoice = 0; iChoice < (int)this->Items.Count() && !IsMeant(Word, this->Items[iChoice].Name, bStarts); iChoice++)
		{
		}
		if(iChoice == (int)this->Items.Count())
		{
			return;
		}
	}
	const CodeItem Item = this->Items[iChoice]; //A copy: it asks again below.
	if(this->PutIn(Item) && Item.iKind == CODEKIND_DIRECTORY)
	{
		(void)this->AskServer('/'); //What is in it.
	}
}

bool CodeCompletion::PutIn(const CodeItem &Item)
{
	CodeEditor *pEditor = &this->pCurrent->Editor;
	const long iStart = pEditor->Send(SCI_POSITIONFROMLINE, Item.iLine) + Item.iColumn;
	const long iCursor = pEditor->CursorPosition();
	//More can have been typed since the answer.
	if(pEditor->ReadOnly() || pEditor->CursorLine() != Item.iLine || iStart > iCursor || !Fits(this->Entered(), Item.Name))
	{
		return false;
	}
	this->Forget();
	pEditor->Send(SCI_BEGINUNDOACTION);
	pEditor->Send(SCI_SETTARGETRANGE, iStart, iCursor);
	pEditor->Send(SCI_REPLACETARGET, Item.NewText.Length(), Item.NewText.Text());
	pEditor->Send(SCI_GOTOPOS, iStart + Item.NewText.Length());
	pEditor->Send(SCI_ENDUNDOACTION);
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
