////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_MAINFORMDESIGNER_CPP_
#define _VISUALDEV_MAINFORMDESIGNER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    MainForm, see MainForm.h: a .form file as a form or as text, and the functions for its events.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/FormFiles/CodeFile.h"
#include "FileTools.h"
#include "FormDesigner.h"
#include "MainForm.h"
#include "Resources.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//Where a word starts that is not a part of a longer one, -1 if it is not there.
static int FindWord(const String &Text, const String &Word, uint uFrom)
{
	while(uFrom < Text.Length())
	{
		const int iFound = InStr(Word.Text(), Text.Text() + uFrom);
		if(iFound < 0)
		{
			return -1;
		}
		const uint uStart = uFrom + iFound;
		const char cBefore = uStart ? Text.Text()[uStart - 1] : ' ';
		const char cAfter = Text.Text()[uStart + Word.Length()];
		if(!CodeFile::IsLetter(cBefore) && !CodeFile::IsDigit(cBefore) && !CodeFile::IsLetter(cAfter) && !CodeFile::IsDigit(cAfter))
		{
			return (int)uStart;
		}
		uFrom = uStart + 1;
	}
	return -1;
}

static String TextOf(Document *pDocument)
{
	long iLength = 0;
	char *pText = pDocument->Editor.Text(&iLength);
	const String Text(pText ? pText : "", pText ? (uint)iLength : 0);
	free(pText);
	return Text;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool MainForm::ShowDesign(Document *pDocument, bool bDesign)
{
	FormDesigner *pDesigner = pDocument->Designer();
	if(bDesign && !pDesigner)
	{
		return false;
	}
	if(bDesign && !pDesigner->Parent())
	{
		pDesigner->PlaceChanged.Add(this, &MainForm::OnCursor);
		pDesigner->HandlerWanted.Add(this, &MainForm::OnHandlerWanted);
		pDesigner->TextWanted.Add(this, &MainForm::OnShowDesign);
		pDesigner->SetVisible(false);
		this->Empty.Add(pDesigner);
		pDocument->SetArea(this->Empty.Width(), this->Empty.Height());
	}
	if(bDesign)
	{
		pDesigner->SetResources(this->ResourcesOf(pDocument->Path()));
	}
	String Why;
	uint uLine = 0;
	const bool bOK = pDocument->ShowDesign(bDesign, &Why, &uLine);
	if(!bOK)
	{
		pDocument->Editor.GoToLine(uLine ? uLine - 1 : 0);
	}
	else if(!bDesign && pDesigner && pDesigner->Selection().Count())
	{
		//At the control that is selected.
		const int iName = FindWord(TextOf(pDocument), pDesigner->Selection()[pDesigner->Selection().Count() - 1] + ":", 0);
		pDocument->Editor.GoToLine((iName >= 0) ? (int)pDocument->Editor.Send(SCI_LINEFROMPOSITION, iName) : 0);
	}
	if(pDocument == this->Current())
	{
		pDocument->Focus();
		this->OnCursor(this);
	}
	this->ShowMessage("");
	if(!bOK)
	{
		char sLine[24];
		snprintf(sLine, sizeof(sLine), "%u: ", uLine);
		this->ShowMessage((pDocument->Name() + ":" + sLine + Why).Text());
	}
	this->UpdateState();
	return bOK;
}

void MainForm::OnShowDesign(Component *pSender)
{
	Document *pDocument = this->Current();
	if(pDocument)
	{
		(void)this->ShowDesign(pDocument, !pDocument->IsDesigned());
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The function for an event, in the class of the application.

static uint EndOfLine(const String &Text, uint uFrom)
{
	const int iBreak = IndexOf(Text.Text() + uFrom, '\n');
	return (iBreak >= 0) ? uFrom + iBreak + 1 : Text.Length();
}

static const char *BreakOf(const String &Text)
{
	return (IndexOf(Text.Text(), '\r') >= 0 || IndexOf(Text.Text(), '\n') < 0) ? "\r\n" : "\n";
}

//In the class, after the last one that handles an event. False if there is no such class.
static bool AddDeclaration(String *pText, const String &Class, const String &Name, const String &Indent)
{
	const String Break(BreakOf(*pText));
	const int iClass = FindWord(*pText, String("class ") + Class, 0);
	const int iOpen = (iClass >= 0) ? IndexOf(pText->Text() + iClass, '{') : -1;
	if(iOpen < 0)
	{
		return false;
	}
	const uint uInside = iClass + iOpen + 1;
	const int iClose = InStr("\n};", pText->Text() + uInside);
	if(iClose < 0)
	{
		return false;
	}
	const uint uEnd = uInside + iClose + 1;
	const int iThere = FindWord(*pText, Name, uInside);
	if(iThere >= 0 && (uint)iThere < uEnd)
	{
		return true;
	}
	uint uAt = uEnd;
	String New = Break + "private:" + Break;
	const int iPrivate = FindWord(*pText, "private", uInside);
	if(iPrivate >= 0 && (uint)iPrivate < uEnd)
	{
		uAt = EndOfLine(*pText, iPrivate);
		New = String();
	}
	for(uint uFrom = uInside; uFrom < uEnd; )
	{
		const int iHandler = InStr("(Component *", pText->Text() + uFrom);
		if(iHandler < 0 || uFrom + iHandler >= uEnd)
		{
			break;
		}
		uFrom = EndOfLine(*pText, uFrom + iHandler);
		uAt = uFrom;
		New = String();
	}
	*pText = pText->Start(uAt) + New + Indent + "virtual void " + Name + "(Component *pSender);" + Break + pText->From(uAt);
	return true;
}

//At the end of a source, but before the lines that close it. Returns the line inside of the function, from 0.
static int AddFunction(String *pText, const String &Class, const String &Name, const String &Indent)
{
	const String Break(BreakOf(*pText));
	uint uAt = 0;
	for(uint uLine = 0; uLine < pText->Length(); uLine = EndOfLine(*pText, uLine))
	{
		uint uFirst = uLine;
		const uint uNext = EndOfLine(*pText, uLine);
		while(uFirst < uNext && (pText->Text()[uFirst] == ' ' || pText->Text()[uFirst] == '\t' || pText->Text()[uFirst] == '\r' || pText->Text()[uFirst] == '\n'))
		{
			uFirst++;
		}
		const char *sLine = pText->Text() + uFirst;
		if(uFirst < uNext && strncmp(sLine, "////", 4) != 0 && strncmp(sLine, "#endif", 6) != 0)
		{
			uAt = uNext;
		}
	}
	String Before = pText->Start(uAt);
	Before += (uAt && Before.Last() != '\n') ? Break : String();
	Before += Break + "void " + Class + "::" + Name + "(Component *pSender)" + Break + "{" + Break;
	int iLine = 0;
	for(const char *sText = Before.Text(); *sText; sText++)
	{
		iLine += (*sText == '\n') ? 1 : 0;
	}
	*pText = Before + Indent + Break + "}" + Break + pText->From(uAt);
	return iLine;
}

//Where the inside of the class starts and ends in a text that defines it, not only names it. False if it does not.
static bool FindClass(const String &Text, const String &Class, uint *pStart, uint *pEnd)
{
	const String Word = String("class ") + Class;
	for(int iClass = FindWord(Text, Word, 0); iClass >= 0; iClass = FindWord(Text, Word, iClass + 1))
	{
		const char *sAfter = Text.Text() + iClass + Word.Length();
		while(*sAfter == ' ' || *sAfter == '\t' || *sAfter == '\r' || *sAfter == '\n')
		{
			sAfter++;
		}
		const int iOpen = (*sAfter == ':' || *sAfter == '{') ? IndexOf(sAfter, '{') : -1;
		const int iClose = (iOpen >= 0) ? InStr("\n};", sAfter + iOpen) : -1;
		if(iClose >= 0)
		{
			*pStart = (uint)(sAfter - Text.Text()) + iOpen + 1;
			*pEnd = (uint)(sAfter - Text.Text()) + iOpen + iClose + 1;
			return true;
		}
	}
	return false;
}

static int LineAt(const String &Text, uint uAt)
{
	int iLine = 0;
	for(uint uFrom = 0; uFrom < uAt; uFrom++)
	{
		iLine += (Text.Text()[uFrom] == '\n') ? 1 : 0;
	}
	return iLine;
}

//The function with its body in the class, before the private part. Returns the line inside of it, from 0.
static int AddInline(String *pText, uint uStart, uint uEnd, const String &Name, const String &Indent)
{
	const String Break(BreakOf(*pText));
	const int iPrivate = FindWord(*pText, "private", uStart);
	uint uAt = (iPrivate >= 0 && (uint)iPrivate < uEnd) ? (uint)iPrivate : uEnd;
	while(uAt > uStart && pText->Text()[uAt - 1] != '\n')
	{
		uAt--;
	}
	String Before = pText->Start(uAt);
	Before += Indent + "virtual void " + Name + "(Component *pSender)" + Break + Indent + "{" + Break;
	const int iLine = LineAt(Before, Before.Length());
	*pText = Before + Indent + Indent + Break + Indent + "}" + Break + ((uAt < uEnd) ? Break : String()) + pText->From(uAt);
	return iLine;
}

//For a form without a .cpp of its own name: the file of the project that has its class, or that defines the function already. Empty if none.
String MainForm::SourceOfClass(const Project *pProject, const String &Base, const String &Class, const String &Name)
{
	List<String> Paths;
	Paths.Add(Base + ".h");
	for(uint uFile = 0; pProject && uFile < pProject->Files().Count(); uFile++)
	{
		const String &File = pProject->Files()[uFile];
		const FILEKIND eKind = Project::KindOf(File);
		if((eKind == FILEKIND_HEADER || Project::IsCompiled(eKind)) && !pProject->IsMade(File))
		{
			Paths.Add(pProject->FullPath(File));
		}
	}
	String Found;
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		const int iOpen = this->IndexOfPath(Paths[uPath]);
		String Text;
		String Why;
		if(iOpen >= 0)
		{
			Text = TextOf(this->Documents[iOpen]);
		}
		else if(!FileTools::ReadText(Paths[uPath], &Text, &Why))
		{
			continue;
		}
		uint uStart = 0;
		uint uEnd = 0;
		if(!Name.IsEmpty() && FindWord(Text, Class + "::" + Name, 0) >= 0)
		{
			return Paths[uPath];
		}
		if(Found.IsEmpty() && FindClass(Text, Class, &uStart, &uEnd))
		{
			Found = Paths[uPath];
		}
	}
	return Found;
}

//Goes to the function in a file that has the whole class, and writes it there if it is not.
void MainForm::GoToClassHandler(Document *pSource, const String &Class, const String &Name)
{
	String Text = TextOf(pSource);
	uint uStart = 0;
	uint uEnd = 0;
	const int iOutside = FindWord(Text, Class + "::" + Name, 0);
	int iLine = (iOutside >= 0) ? LineAt(Text, iOutside) : -1;
	bool bDeclared = false;
	bool bWritten = false;
	if(iLine < 0 && FindClass(Text, Class, &uStart, &uEnd))
	{
		const int iThere = FindWord(Text, Name, uStart);
		if(iThere >= 0 && (uint)iThere < uEnd)
		{
			const int iBody = IndexOf(Text.Text() + iThere, '{');
			const int iSemicolon = IndexOf(Text.Text() + iThere, ';');
			bDeclared = iBody < 0 || (iSemicolon >= 0 && iSemicolon < iBody);
			iLine = bDeclared ? -1 : LineAt(Text, iThere + iBody) + 1;
		}
		if(iLine < 0)
		{
			iLine = bDeclared ? AddFunction(&Text, Class, Name, this->Chosen.Indent()) : AddInline(&Text, uStart, uEnd, Name, this->Chosen.Indent());
			pSource->Editor.ReplaceText(Text);
			bWritten = true;
		}
	}
	pSource->Editor.GoToLine((iLine >= 0) ? iLine : 0);
	if(bWritten) //Where the first line of it goes.
	{
		pSource->Editor.GoToPlace(iLine, (int)this->Chosen.Indent().Length() * (bDeclared ? 1 : 2));
	}
	pSource->Focus();
	this->UpdateState();
}

void MainForm::OnHandlerWanted(Component *pSender)
{
	Document *pForm = this->Current();
	if(!pForm || !pForm->IsDesigned())
	{
		return;
	}
	const FormFile Form = *pForm->Designer()->File();
	const String Name = pForm->Designer()->Handler();
	const String Class = Form.ClassName();
	const String Base = Files::WithoutExtension(Form.Path);
	const HistoryPlace From = this->Here();

	//What is on the form now, also when it is not saved: the names are completed in the function.
	String Before;
	String After;
	String Why;
	uint uLine = 0;
	(void)FileTools::ReadText(Form.HeaderPath(), &Before, &Why);
	const Project *pProject = this->ProjectOf(Form.Path);
	if(pProject && Form.Generate(this->ResourcesOf(Form.Path), pProject->CodeOptions(), &Why, &uLine))
	{
		(void)FileTools::ReadText(Form.HeaderPath(), &After, &Why);
	}

	//The class is usually in a .h and a .cpp with the name of the form, but it can be anywhere in the project.
	String Source = Base + ".cpp";
	String Ignored;
	const bool bOwn = this->IndexOfPath(Source) >= 0 || FileTools::ReadText(Source, &Ignored, &Why);
	if(!bOwn && (Source = this->SourceOfClass(pProject, Base, Class, Name)).IsEmpty())
	{
		this->ShowError(String("No file of the project has the class ") + Class + ". Add it to " + Files::Name(Base) + ".h, then try again.");
		return;
	}
	Document *pSource = this->OpenDocument(Source);
	if(!pSource)
	{
		return;
	}
	if(!After.IsEmpty() && !After.Is(Before.Text()))
	{
		this->Completion.Restart();
	}
	this->History.Leave(From);
	if(!bOwn)
	{
		if(!Name.IsEmpty())
		{
			this->GoToClassHandler(pSource, Class, Name);
		}
		return;
	}
	if(Name.IsEmpty())
	{
		return;
	}
	String Text = TextOf(pSource);
	const int iThere = FindWord(Text, Class + "::" + Name, 0);
	if(iThere >= 0)
	{
		pSource->Editor.GoToLine((int)pSource->Editor.Send(SCI_LINEFROMPOSITION, iThere));
		pSource->Focus();
		return;
	}

	//The header first: in its tab if it has one, so that nothing that is not saved gets lost.
	const String Header = Base + ".h";
	const int iHeader = this->IndexOfPath(Header);
	String HeaderText;
	bool bOK = true;
	if(iHeader >= 0)
	{
		HeaderText = TextOf(this->Documents[iHeader]);
	}
	else{
		bOK = FileTools::ReadText(Header, &HeaderText, &Why);
	}
	if(bOK && !AddDeclaration(&HeaderText, Class, Name, this->Chosen.Indent()))
	{
		Why = Header + " has no class " + Class + ". Add \"virtual void " + Name + "(Component *pSender);\" to it.";
		bOK = false;
	}
	if(bOK && iHeader >= 0)
	{
		this->Documents[iHeader]->Editor.ReplaceText(HeaderText);
		this->ShowTabText(iHeader);
	}
	else if(bOK)
	{
		bOK = FileTools::WriteText(Header, HeaderText, &Why);
	}

	const int iLine = AddFunction(&Text, Class, Name, this->Chosen.Indent());
	pSource->Editor.ReplaceText(Text);
	pSource->Editor.GoToLine(iLine);
	pSource->Editor.GoToPlace(iLine, (int)this->Chosen.Indent().Length());
	pSource->Focus();
	this->UpdateState();
	if(!bOK)
	{
		this->ShowError(Why);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
