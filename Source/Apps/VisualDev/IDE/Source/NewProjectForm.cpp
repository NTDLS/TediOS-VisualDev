////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_NEWPROJECTFORM_CPP_
#define _VISUALDEV_NEWPROJECTFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    NewProjectForm, see NewProjectForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"
#include "Common/Text/Text.h"

#include "Common/BuildTools/Files.h"
#include "FileTools.h"
#include "NewProjectForm.h"
#include "TOSVersion.H"

#define TEMPLATES_DIRECTORY	"Templates"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

NewProjectForm::NewProjectForm(const char *sLocation)
{
	this->LocationBox.SetText(sLocation);
	this->LoadTemplates();
	this->Templates.SetSelectedIndex(0);
	(void)this->NameBox.Focus();
}

static int CompareTemplates(const PROJECTTEMPLATE &First, const PROJECTTEMPLATE &Second)
{
	return First.iOrder - Second.iOrder;
}

void NewProjectForm::LoadTemplates(void)
{
	char sDirectory[APPLICATION_MAX_PATH];
	AppSettings::GetPath(TOS_APP_ID, TEMPLATES_DIRECTORY, sDirectory);
	List<String> Names;
	FileTools::ListDirectory(sDirectory, true, &Names);
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		DataDocument Document;
		const String Path = String(sDirectory) + "\\" + Names[uName];
		if(Document.Load((Path + "\\Project" PROJECT_EXTENSION).Text(), DATA_FORMAT_JSON))
		{
			PROJECTTEMPLATE New;
			New.Path = Path;
			New.Title = Document.GetText("title", Names[uName].Text());
			New.Description = Document.GetText("description", "");
			New.iOrder = Document.GetInt("order", 100);
			this->Found.Add(New);
		}
	}
	this->Found.Sort(CompareTemplates);
	for(uint uTemplate = 0; uTemplate < this->Found.Count(); uTemplate++)
	{
		(void)this->Templates.Add(this->Found[uTemplate].Title.Text(), NULL, ICON_APPLICATION);
	}
}

void NewProjectForm::OnTemplate(Component *pSender)
{
	const int iTemplate = this->Templates.SelectedIndex();
	this->Description.SetText((iTemplate >= 0) ? this->Found[iTemplate].Description.Text() : "");
}

//What every file of a template can have in its text: $name$. In the names of files that is _name_, because "$" is not valid on a CD.
static String Fill(const String &Text, const char *sFind, const String &Name)
{
	const uint uFind = strlen(sFind);
	String Out;
	for(const char *sText = Text.Text(); *sText; )
	{
		if(strncmp(sText, sFind, uFind) == 0)
		{
			Out += Name;
			sText += uFind;
		}
		else{
			Out += *sText++;
		}
	}
	return Out;
}

//Text with the name of the project in it. A picture stays as it is.
bool NewProjectForm::CopyFile(const String &From, const String &To, const String &Name, String *pWhy)
{
	if(!FileTools::MakeDirectory(Files::Directory(To), pWhy))
	{
		return false;
	}
	if(Files::Extension(From).IsSameName(".png"))
	{
		return FileTools::CopyFile(From, To, pWhy);
	}
	String Text;
	return FileTools::ReadText(From, &Text, pWhy) && FileTools::WriteText(To, Fill(Text, "$name$", Name), pWhy);
}

bool NewProjectForm::Create(const String &Template, const String &Directory, const String &Name, String *pWhy)
{
	const String Path = Directory + "\\" + Name + PROJECT_EXTENSION;
	String Text;
	if(!FileTools::ReadText(Template + "\\Project" PROJECT_EXTENSION, &Text, pWhy) || !FileTools::MakeDirectory(Directory, pWhy)
		|| !FileTools::WriteText(Path, Fill(Text, "$name$", Name), pWhy))
	{
		return false;
	}
	Project New;
	Project Old;		//Of the template, which still has the "$name$" in the names of files.
	if(!New.Load(Path.Text(), pWhy) || !Old.Load((Template + "\\Project" PROJECT_EXTENSION).Text(), pWhy))
	{
		return false;
	}
	for(uint uFolder = 0; uFolder < Old.Folders.Count(); uFolder++)
	{
		const List<String> &Names = Old.Folders[uFolder].Files;
		for(uint uFile = 0; uFile < Names.Count(); uFile++)
		{
			const String To = New.FullPath(Fill(Names[uFile], "$name$", Name));
			if(!this->CopyFile(Template + "\\" + Fill(Names[uFile], "$name$", "_name_"), To, Name, pWhy))
			{
				return false;
			}
		}
	}
	this->Result = Path;
	return New.Save(pWhy); //Without what only a template has.
}

void NewProjectForm::OnOk(Component *pSender)
{
	const String Name(this->NameBox.Text());
	const int iTemplate = this->Templates.SelectedIndex();
	if(iTemplate < 0)
	{
		this->Warn("There are no templates, they are in the directory " TEMPLATES_DIRECTORY " of Visual Dev.");
		return;
	}
	//It is also in the names of files, and in the text of the source.
	bool bValid = !Name.IsEmpty() && Name.Text()[0] != ' ' && Name.Last() != ' ';
	for(const char *sText = Name.Text(); *sText; sText++)
	{
		bValid = bValid && (TextDocument::IsWordChar(*sText) || *sText == ' ' || *sText == '-') && (byte)*sText < 128;
	}
	if(!bValid)
	{
		this->Warn("Type a name for the project, with letters, digits, spaces, \"-\" and \"_\".");
		this->NameBox.Focus();
		return;
	}
	char sDirectory[APPLICATION_MAX_PATH];
	if(!this->LocationBox.Text()[0] || !FullPath((String(this->LocationBox.Text()) + "\\" + Name).Text(), sDirectory))
	{
		this->Warn("Type where the project goes, like C:\\Projects.");
		this->LocationBox.Focus();
		return;
	}
	SYSFILEINFO Info;
	if(FileSystem::GetFileInfo(sDirectory, &Info))
	{
		this->Warn((String(sDirectory) + " exists already. Use another name.").Text());
		this->NameBox.Focus();
		return;
	}
	String Why;
	if(!this->Create(this->Found[iTemplate].Path, sDirectory, Name, &Why))
	{
		this->Warn(Why.Text());
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
