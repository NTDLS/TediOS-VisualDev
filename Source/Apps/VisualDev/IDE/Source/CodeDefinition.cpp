////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEDEFINITION_CPP_
#define _VISUALDEV_CODEDEFINITION_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The part of CodeCompletion that finds where a name is defined, see CodeCompletion.h.

    clangd knows the files that it was told, with their headers. For a function of another file it only knows the declaration in the header. Then the
    files of the project that have its name in them are told too. When clangd has read one of them it is asked again, until it knows the definition.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Forms/TextFile.h"
#include "Common/BuildTools/Files.h"

#include "CodeCompletion.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_FILES			8					//That are read for one definition.
#define MAX_FILE_LENGTH		(4 * 1024 * 1024)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Document *CodeCompletion::DocumentOf(const String &Path)
{
	for(uint uDocument = 0; uDocument < this->Documents.Count(); uDocument++)
	{
		if(this->Documents[uDocument]->Path().IsSameName(Path.Text()) || this->Documents[uDocument]->ServerPath.IsSameName(Path.Text()))
		{
			return this->Documents[uDocument];
		}
	}
	return NULL;
}

String CodeCompletion::LineOf(const CodePlace &Place)
{
	Document *pDocument = this->DocumentOf(Place.Path);
	if(pDocument)
	{
		return (Place.iLine < pDocument->Editor.LineCount()) ? CodeEditor::LineText(&pDocument->Editor, Place.iLine) : String();
	}
	char sWhy[TEXTFILE_WHY_SIZE];
	uint uLength;
	char *pText = TextFile::Read(Place.Path.Text(), MAX_FILE_LENGTH, &uLength, sWhy);
	if(!pText)
	{
		return String();
	}
	uint uStart = 0;
	for(int iLine = 0; iLine < Place.iLine && uStart < uLength; uStart++)
	{
		iLine += (pText[uStart] == '\n') ? 1 : 0;
	}
	uint uEnd = uStart;
	while(uEnd < uLength && pText[uEnd] != '\n' && pText[uEnd] != '\r')
	{
		uEnd++;
	}
	const String Line(pText + uStart, uEnd - uStart);
	free(pText);
	return Line;
}

//clangd remembers what was in a file that it does not have any more. That can have changed.
bool CodeCompletion::IsAt(const CodePlace &Place, const String &Name)
{
	const String Line = this->LineOf(Place);
	return Place.iColumn < (int)Line.Length() && strncmp(Line.Text() + Place.iColumn, Name.Text(), Name.Length()) == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool CodeCompletion::Locate(bool bDeclaration, String *pWhy)
{
	if(!this->CanAsk(pWhy))
	{
		return false;
	}
	this->EndSearch();
	if(!this->Tell())
	{
		*pWhy = "clangd could not be started.";
		return false;
	}
	this->bDeclaration = bDeclaration;
	this->bSearched = false;
	this->pAskedIn = this->pCurrent;
	this->iPlaceAskedAt = this->pCurrent->Editor.CursorPosition();
	this->uPlaceChanges = this->pCurrent->Changes();
	this->FoundName = this->pCurrent->Editor.WordAtCursor();
	this->AskPlaces();
	return true;
}

void CodeCompletion::AskPlaces(void)
{
	CodeEditor *pEditor = &this->pAskedIn->Editor;
	const int iLine = (int)pEditor->Send(SCI_LINEFROMPOSITION, this->iPlaceAskedAt);
	this->uPlaceQuestion = this->Server.Locate(this->pAskedIn->ServerPath, iLine, (int)(this->iPlaceAskedAt - pEditor->Send(SCI_POSITIONFROMLINE, iLine)),
		this->bDeclaration);
}

void CodeCompletion::OnPlacesFound(Component *pSender)
{
	if(!this->uPlaceQuestion || this->Server.Answered() != this->uPlaceQuestion)
	{
		return;
	}
	this->uPlaceQuestion = 0;
	this->bWentOn = !this->pAskedIn || this->pAskedIn != this->pCurrent || this->pAskedIn->Changes() != this->uPlaceChanges
		|| this->pAskedIn->Editor.CursorPosition() != this->iPlaceAskedAt;
	if(this->bWentOn)
	{
		this->EndSearch();
		this->PlacesFound.Raise(NULL);
		return;
	}
	const List<CodePlace> Found = this->Server.Places();
	const String Name = this->Server.SymbolName();
	const CodePlace Declared = this->Server.Declaration();
	const bool bKnown = Found.Count() && !(Found[0].iLine == Declared.iLine && Found[0].iColumn == Declared.iColumn
		&& Found[0].Path.IsSameName(Declared.Path.Text())) && this->IsAt(Found[0], Name);
	if(!this->bDeclaration && this->Server.IsOnlyDeclared() && !bKnown)
	{
		if(this->uFilesToRead)
		{
			return; //SearchedFile() asks again.
		}
		if(!this->bSearched && this->SearchFiles())
		{
			return;
		}
	}
	this->EndSearch();
	this->FoundPlaces = Found;
	this->PlacesFound.Raise(NULL);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The other files.

//Those with the name of the declaring file come first: MainForm.cpp for MainForm.h.
bool CodeCompletion::SearchFiles(void)
{
	this->bSearched = true;
	char sSystem[APPLICATION_MAX_PATH];
	const CodePlace Declared = this->Server.Declaration();
	if(!this->pProject || !this->pProject->IsOpen()
		|| (FindSystemFile("Development", sSystem) && Declared.Path.Start(strlen(sSystem)).IsSameName(sSystem)))
	{
		return false; //The SDK has no sources.
	}
	const String Start = Files::WithoutExtension(Files::Name(Declared.Path));
	for(int iPass = 0; iPass < 2; iPass++)
	{
		for(uint uFolder = 0; uFolder < this->pProject->Folders.Count(); uFolder++)
		{
			const List<String> &Names = this->pProject->Folders[uFolder].Files;
			for(uint uFile = 0; uFile < Names.Count() && this->SearchedFiles.Count() < MAX_FILES; uFile++)
			{
				const bool bSame = Files::WithoutExtension(Files::Name(Names[uFile])).IsSameName(Start.Text());
				const FILEKIND eKind = Project::KindOf(Names[uFile]);
				const String Path = this->pProject->FullPath(Names[uFile]);
				if(bSame == (iPass == 0) && (eKind == FILEKIND_CPP || eKind == FILEKIND_C || eKind == FILEKIND_HEADER) && !Path.IsSameName(Declared.Path.Text())
					&& this->TellFile(Path))
				{
					this->SearchedFiles.Add(Path);
				}
			}
		}
	}
	this->uFilesToRead = this->SearchedFiles.Count();
	return this->uFilesToRead != 0;
}

//False if it can not have the definition, or if clangd has it already.
bool CodeCompletion::TellFile(const String &Path)
{
	Document *pDocument = this->DocumentOf(Path);
	if(pDocument && !pDocument->ServerPath.IsEmpty())
	{
		return false;
	}
	//The name of the class without the namespaces.
	const char *sContainer = this->Server.SymbolContainer().Text();
	for(int iColons = InStr("::", sContainer); iColons >= 0; iColons = InStr("::", sContainer))
	{
		sContainer += iColons + 2;
	}
	char sWhy[TEXTFILE_WHY_SIZE];
	uint uLength = 0;
	char *pText = pDocument ? pDocument->Editor.Text() : TextFile::Read(Path.Text(), MAX_FILE_LENGTH, &uLength, sWhy);
	if(!pText)
	{
		return false;
	}
	const String Text = pDocument ? String(pText) : String(pText, uLength);
	free(pText);
	return InStr(this->Server.SymbolName().Text(), Text.Text()) >= 0
		&& (!*sContainer || *sContainer == '(' || InStr(sContainer, Text.Text()) >= 0) && this->Server.Tell(Path, Project::KindOf(Path), 1, Text.Text(), Text.Length());
}

//clangd has read a file.
void CodeCompletion::SearchedFile(const String &Path)
{
	for(uint uFile = 0; uFile < this->SearchedFiles.Count() && this->uFilesToRead; uFile++)
	{
		if(this->SearchedFiles[uFile].IsSameName(Path.Text()))
		{
			this->uFilesToRead--;
			if(this->pAskedIn)
			{
				this->AskPlaces();
			}
			return;
		}
	}
}

void CodeCompletion::EndSearch(void)
{
	this->uPlaceQuestion = 0;
	this->Server.CancelLocate();
	for(uint uFile = 0; uFile < this->SearchedFiles.Count(); uFile++)
	{
		Document *pDocument = this->DocumentOf(this->SearchedFiles[uFile]);
		if(!pDocument || pDocument->ServerPath.IsEmpty()) //It can have been opened since then.
		{
			this->Server.Forget(this->SearchedFiles[uFile]);
		}
	}
	this->SearchedFiles.Clear();
	this->uFilesToRead = 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
