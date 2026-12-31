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
#include "Resources.h"
#include "AppId.h"

#define TEMPLATES_DIRECTORY	"Templates"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

NewProjectForm::NewProjectForm(const char *sLocation, bool bOpen, bool bAdd)
{
	this->bOpen = bOpen;
	this->bForSolution = false;
	this->bOwnName = false;
	this->bFilling = false;
	this->ForBox.SetSelectedIndex((bOpen && bAdd) ? 1 : 0);
	this->SameBox.SetChecked(true);
	this->LocationBox.SetText(sLocation);
	this->LoadTemplates();
	this->Templates.SetSelectedIndex(0);
	this->OnFor(this);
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
	(void)this->Templates.Add("Blank solution", NULL, ICON_APPLICATION);
}

bool NewProjectForm::IsBlank(void)
{
	return this->Templates.SelectedIndex() == (int)this->Found.Count();
}

void NewProjectForm::OnTemplate(Component *pSender)
{
	const int iTemplate = this->Templates.SelectedIndex();
	this->Description.SetText(this->IsBlank() ? "Only a solution. Projects can be added to it later." : (iTemplate >= 0) ? this->Found[iTemplate].Description.Text() : "");
	this->OnFor(pSender);
}

//The solution has the name of the project until another one is typed.
void NewProjectForm::OnName(Component *pSender)
{
	if(!this->bOwnName)
	{
		this->bFilling = true;
		this->SolutionBox.SetText(this->NameBox.Text());
		this->bFilling = false;
	}
}

void NewProjectForm::OnSolutionName(Component *pSender)
{
	this->bOwnName = this->bFilling ? this->bOwnName : this->SolutionBox.Text()[0] != '\0';
}

//What can be chosen.
void NewProjectForm::OnFor(Component *pSender)
{
	const bool bBlank = this->IsBlank();
	const bool bNew = this->ForBox.SelectedIndex() == 0;
	this->ForBox.SetEnabled(this->bOpen && !bBlank);
	this->SameBox.SetEnabled(bNew && !bBlank);
	this->SolutionBox.SetEnabled(bNew && !bBlank);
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
	this->Result = Path;
	return New.Load(Path.Text(), pWhy, false) && New.Save(pWhy)	//Without what only a template has.
		&& this->CopyTree(Template, Directory, Name, pWhy);
}

//All files of the template, except its project.
bool NewProjectForm::CopyTree(const String &From, const String &To, const String &Name, String *pWhy)
{
	List<String> Names;
	FileTools::ListDirectory(From, false, &Names);
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		if(!Files::Extension(Names[uName]).IsSameName(PROJECT_EXTENSION)
			&& !this->CopyFile(From + "\\" + Names[uName], To + "\\" + Fill(Names[uName], "_name_", Name), Name, pWhy))
		{
			return false;
		}
	}
	Names.Clear();
	FileTools::ListDirectory(From, true, &Names);
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		if(!this->CopyTree(From + "\\" + Names[uName], To + "\\" + Names[uName], Name, pWhy))
		{
			return false;
		}
	}
	return true;
}

bool NewProjectForm::CreateSolution(const String &Path, const String &First, String *pWhy)
{
	Solution New;
	New.Path = Path;
	this->NewSolution = Path;
	return FileTools::MakeDirectory(Files::Directory(Path), pWhy) && (First.IsEmpty() || New.Add(First, pWhy, false)) && New.Save(pWhy);
}

//It is also in the names of files, and in the text of the source.
bool NewProjectForm::CheckName(TextBox *pBox)
{
	const String Name(pBox->Text());
	bool bValid = !Name.IsEmpty() && Name.Text()[0] != ' ' && Name.Last() != ' ';
	for(const char *sText = Name.Text(); *sText; sText++)
	{
		bValid = bValid && (TextDocument::IsWordChar(*sText) || *sText == ' ' || *sText == '-') && (byte)*sText < 128;
	}
	if(!bValid)
	{
		this->Warn("Type a name, with letters, digits, spaces, \"-\" and \"_\".");
		(void)pBox->Focus();
	}
	return bValid;
}

void NewProjectForm::OnOk(Component *pSender)
{
	const String Name(this->NameBox.Text());
	const int iTemplate = this->Templates.SelectedIndex();
	const bool bBlank = this->IsBlank();
	const bool bNew = bBlank || this->ForBox.SelectedIndex() == 0;
	const bool bOwn = bNew && !bBlank && !this->SameBox.Checked();	//The solution has a directory, and the project another one in it.
	if(iTemplate < 0 || !this->CheckName(&this->NameBox) || (bNew && !bBlank && !this->CheckName(&this->SolutionBox)))
	{
		return;
	}
	const String SolutionName = bBlank ? Name : String(this->SolutionBox.Text());
	char sDirectory[APPLICATION_MAX_PATH];
	if(!this->LocationBox.Text()[0] || !FullPath((String(this->LocationBox.Text()) + "\\" + (bOwn ? SolutionName : Name)).Text(), sDirectory))
	{
		this->Warn("Type where it goes, like C:\\Projects.");
		this->LocationBox.Focus();
		return;
	}
	SYSFILEINFO Info;
	if(FileSystem::GetFileInfo(sDirectory, &Info))
	{
		this->Warn((String(sDirectory) + " exists already. Use another name.").Text());
		(void)(bOwn ? this->SolutionBox : this->NameBox).Focus();
		return;
	}
	const String Top(sDirectory);
	String Why;
	this->bForSolution = !bNew;
	if((!bBlank && !this->Create(this->Found[iTemplate].Path, bOwn ? Top + "\\" + Name : Top, Name, &Why))
		|| (bNew && !this->CreateSolution(Top + "\\" + SolutionName + SOLUTION_EXTENSION, this->Result, &Why)))
	{
		this->Warn(Why.Text());
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
