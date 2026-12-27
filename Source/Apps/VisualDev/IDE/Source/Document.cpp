////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DOCUMENT_CPP_
#define _VISUALDEV_DOCUMENT_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Document, see Document.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/CodeTools/Project.h"
#include "Common/CodeTools/Solution.h"
#include "Common/FormFiles/FormFile.h"
#include "FormDesigner.h"
#include "Document.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_FILE_SIZE	(16 * 1024 * 1024)

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//For SetLanguage(), NULL for plain text.
static const char *LanguageOf(const String &Path)
{
	switch(Project::KindOf(Path))
	{
		case FILEKIND_CPP:
		case FILEKIND_C:
		case FILEKIND_HEADER:	return "cpp";
		case FILEKIND_NASM:		return "asm";
		case FILEKIND_GAS:		return "gas";
		default:				break;
	}
	static const char * const gJson[] = { PROJECT_EXTENSION, SOLUTION_EXTENSION, PROJECT_USER_EXTENSION };
	for(uint uExtension = 0; uExtension < sizeof(gJson) / sizeof(gJson[0]); uExtension++)
	{
		if(Files::Extension(Path).IsSameName(gJson[uExtension]))
		{
			return "json";
		}
	}
	if(FormFile::IsFormFile(Path))
	{
		return "yaml";
	}
	const char *sLanguage = ScintillaEditor::LanguageOfFile(Path.Text());
	return (!sLanguage && IndexOf(Files::Name(Path).Text(), '.') < 0) ? "cpp" : sLanguage; //Without an extension it is a header of C++, like "vector".
}

Document::Document(void)
{
	this->pOptions = NULL;
	this->sLanguage = NULL;
	this->uTime = 0;
	this->uSize = 0;
	this->uChanges = 1;
	this->uToldChanges = 0;
	this->pDesigner = NULL;
	this->bDesigned = false;
	this->bShown = false;
	this->Editor.Changed.Add(this, &Document::OnChanged);
}

Document::~Document(void)
{
	delete this->pDesigner;
}

FormDesigner *Document::Designer(void)
{
	if(!this->pDesigner && FormFile::IsFormFile(this->sPath))
	{
		this->pDesigner = new FormDesigner(&this->Editor);
	}
	return this->pDesigner;
}

bool Document::ShowDesign(bool bDesign, String *pWhy, uint *pLine)
{
	const bool bOK = !bDesign || (this->Designer() && this->pDesigner->Read(this->sPath, pWhy, pLine));
	this->bDesigned = bDesign && bOK;
	this->SetShown(this->bShown);
	return bOK;
}

void Document::SetShown(bool bShown)
{
	this->bShown = bShown;
	this->Editor.SetVisible(bShown && !this->bDesigned);
	if(this->pDesigner)
	{
		this->pDesigner->SetVisible(bShown && this->bDesigned);
	}
}

void Document::SetArea(int iWidth, int iHeight)
{
	this->Editor.SetBounds(0, 0, iWidth, iHeight);
	if(this->pDesigner)
	{
		this->pDesigner->SetBounds(0, 0, iWidth, iHeight);
	}
}

void Document::Focus(void)
{
	if(this->bDesigned)
	{
		this->pDesigner->FocusSurface();
	}
	else{
		(void)this->Editor.Focus();
	}
}

void Document::Remember(void)
{
	SYSFILEINFO Info;
	if(!this->sPath.IsEmpty() && FileSystem::GetFileInfo(this->sPath.Text(), &Info))
	{
		this->uTime = Files::TimeNumber(&Info.Modified);
		this->uSize = Info.uSize;
	}
}

bool Document::ChangedOnDisk(void)
{
	SYSFILEINFO Info;
	return !this->sPath.IsEmpty() && FileSystem::GetFileInfo(this->sPath.Text(), &Info)
		&& (Files::TimeNumber(&Info.Modified) != this->uTime || Info.uSize != this->uSize);
}

bool Document::Load(const char *sPath, String *pWhy)
{
	const int iLine = this->Editor.CursorLine();
	const int iColumn = this->Editor.CursorColumn();
	const bool bAgain = this->sPath.IsSameName(sPath);
	char sWhy[TEXTFILE_WHY_SIZE];
	const bool bReadOnly = this->Editor.ReadOnly();
	this->Editor.SetReadOnly(false);
	const bool bLoaded = this->Editor.LoadFile(sPath, MAX_FILE_SIZE, sWhy);
	this->Editor.SetReadOnly(bReadOnly);
	if(!bLoaded)
	{
		*pWhy = sWhy;
		return false;
	}
	this->SetPath(sPath);
	this->Remember();
	if(bAgain)
	{
		const long iCursor = this->Editor.Send(SCI_FINDCOLUMN, iLine, iColumn);
		this->Editor.Select(iCursor, iCursor);
	}
	if(this->bDesigned)
	{
		String Mistake;
		uint uMistake = 0;
		(void)this->ShowDesign(true, &Mistake, &uMistake); //With a mistake the text is displayed.
	}
	return true;
}

bool Document::Save(const char *sPath, String *pWhy)
{
	char sWhy[TEXTFILE_WHY_SIZE];
	if(!this->Editor.SaveFile(sPath, sWhy))
	{
		*pWhy = sWhy;
		return false;
	}
	this->SetPath(sPath);
	this->Remember();
	return true;
}

void Document::SetPath(const String &Path)
{
	const bool bOther = !this->sPath.Is(Path.Text());
	this->sPath = Path;
	this->sName = Files::Name(this->sPath);
	this->SetLanguage(LanguageOf(this->sPath));
	if(bOther && this->bDesigned)
	{
		String Mistake;
		uint uMistake = 0;
		(void)this->ShowDesign(FormFile::IsFormFile(Path), &Mistake, &uMistake); //The class has another name.
	}
}

void Document::SetLanguage(const char *sNew)
{
	this->sLanguage = sNew;
	(void)this->Editor.SetLanguage(sNew);
	this->SetOptions(this->pOptions);
}

void Document::SetOptions(const Options *pOptions)
{
	this->pOptions = pOptions;
	if(pOptions)
	{
		pOptions->Apply(&this->Editor, this->sLanguage);
	}
}

void Document::SetUntitled(const char *sName)
{
	this->sName = sName;
	this->SetLanguage("cpp");
}

bool Document::IsUnused(void)
{
	return this->sPath.IsEmpty() && !this->IsModified() && this->Editor.Length() == 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
