////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_ICONFORM_CPP_
#define _VISUALDEV_ICONFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    IconForm, see IconForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"
#include "Common/Imaging/Icons.h"

#include "Common/BuildTools/Files.h"
#include "Common/FormFiles/CodeFile.h"
#include "FileTools.h"
#include "IconForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define SMALL_ENDING		"_16.png"
#define LARGE_ENDING		"_32.png"

static bool EndsWith(const String &Path, const char *sEnding)
{
	const uint uEnding = strlen(sEnding);
	return Path.Length() > uEnding && String(Path.Text() + Path.Length() - uEnding).IsSameName(sEnding);
}

//The other one of a pair: "Save_32.png" of "Save_16.png". Both endings are as long.
static String Pair(const String &Path, const char *sFrom, const char *sTo)
{
	return EndsWith(Path, sFrom) ? Path.Start(Path.Length() - strlen(sFrom)) + sTo : String();
}

IconForm::IconForm(const String &Directory, const String &Value, bool bLarge)
{
	this->Directory = Directory;
	this->bLarge = bLarge;
	this->AddOwn();
	this->AddSystem();
	const String Now = Value.IsEmpty() ? String() : Files::Combine(Directory, Value);
	int iNow = -1;
	for(uint uIcon = 0; uIcon < this->Icons.Count(); uIcon++)
	{
		iNow = this->Icons[uIcon].File.IsSameName(Now.Text()) ? (int)uIcon : iNow;
	}
	this->Fill(iNow);
	(void)this->Filter.Focus();
}

IconForm::~IconForm(void)
{
	for(uint uImage = 0; uImage < this->Own.Count(); uImage++)
	{
		delete this->Own[uImage];
	}
}

String IconForm::NameOf(const String &Path)
{
	const String Name = Files::WithoutExtension(Files::Name(Path));
	uint uLength = Name.Length();
	while(uLength && CodeFile::IsDigit(Name.Text()[uLength - 1]))
	{
		uLength--;
	}
	return (uLength > 1 && uLength < Name.Length() && Name.Text()[uLength - 1] == '_') ? Name.Start(uLength - 1) : Name;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The list.

//Those that the project has already. The large one of a pair is not in the list.
void IconForm::AddOwn(void)
{
	const List<String> Found = Files::InDirectory(this->Directory + "\\" ICONS_DIRECTORY);
	for(uint uFile = 0; uFile < Found.Count(); uFile++)
	{
		const bool bSmall = EndsWith(Found[uFile], SMALL_ENDING);
		if(!Files::Extension(Found[uFile]).IsSameName(".png") || (!bSmall && Files::Exists(Pair(Found[uFile], LARGE_ENDING, SMALL_ENDING))))
		{
			continue;
		}
		Image *pImage = new Image();
		(void)pImage->Load(Found[uFile].Text());
		this->Own.Add(pImage);
		ICONCHOICE New;
		New.Name = (bSmall ? NameOf(Found[uFile]) : Files::WithoutExtension(Files::Name(Found[uFile]))) + " (of the project)";
		New.File = Found[uFile];
		New.pImage = pImage;
		this->Icons.Add(New);
	}
}

static int CompareIcons(const String &First, const String &Second)
{
	return CompareNames(First.Text(), Second.Text());
}

//Not those that the project has already.
void IconForm::AddSystem(void)
{
	const char *sDirectory = ::Icons::Directory();
	const List<String> Found = sDirectory ? Files::InDirectory(sDirectory) : List<String>();
	List<String> Names;
	for(uint uFile = 0; uFile < Found.Count(); uFile++)
	{
		if(EndsWith(Found[uFile], SMALL_ENDING) && !Files::Exists(this->Directory + "\\" ICONS_DIRECTORY "\\" + Files::Name(Found[uFile])))
		{
			Names.Add(NameOf(Found[uFile]));
		}
	}
	Names.Sort(CompareIcons); //The files had more behind their name: Copy1_16 comes before Copy_16.
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		ICONCHOICE New;
		New.Name = Names[uName];
		New.File = String(sDirectory) + "\\" + Names[uName] + SMALL_ENDING;
		New.pImage = NULL; //Only read when it is in the list.
		this->Icons.Add(New);
	}
}

//The text without spaces and small letters.
static String Plain(const char *sText)
{
	String Out;
	for(; *sText; sText++)
	{
		if(*sText != ' ')
		{
			Out += (char)ToUpper(*sText);
		}
	}
	return Out;
}

void IconForm::Fill(int iSelect)
{
	const String Wanted = Plain(this->Filter.Text());
	this->Choices.Clear();
	for(uint uIcon = 0; uIcon < this->Icons.Count(); uIcon++)
	{
		ICONCHOICE &Icon = this->Icons[uIcon];
		if(!Wanted.IsEmpty() && InStr(Wanted.Text(), Plain(Icon.Name.Text()).Text()) < 0)
		{
			continue;
		}
		Icon.pImage = Icon.pImage ? Icon.pImage : ::Icons::Get(Icon.Name.Text());
		const int iItem = this->Choices.Add(Icon.Name.Text(), (void *)(size_t)uIcon);
		this->Choices.SetItemImage(iItem, Icon.pImage);
		if((int)uIcon == iSelect)
		{
			this->Choices.SetSelectedIndex(iItem);
		}
	}
	if(this->Choices.SelectedIndex() < 0 && this->Choices.Count() && !Wanted.IsEmpty())
	{
		this->Choices.SetSelectedIndex(0); //For Enter.
	}
	this->Choices.EnsureVisible(this->Choices.SelectedIndex());
}

int IconForm::Selected(void)
{
	const int iItem = this->Choices.SelectedIndex();
	return (iItem < 0) ? -1 : (int)(size_t)this->Choices.ItemTag(iItem);
}

void IconForm::OnFilter(Component *pSender)
{
	this->Fill(this->Selected());
}

void IconForm::OnActivated(Component *pSender)
{
	this->OkButton.PerformClick();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Choosing one.

//The project gets its copy, if it does not have it. False after a message.
bool IconForm::Take(const String &File)
{
	String Path;
	String Why;
	this->Paths.Clear();
	if(!FileTools::TakeIcon(File, this->Directory, &Path, &Why))
	{
		this->Warn(Why.Text());
		return false;
	}
	this->Paths.Add(Path);
	String Large = Pair(File, SMALL_ENDING, LARGE_ENDING);
	const char *sSystem = ::Icons::Directory();
	const String Origin = sSystem ? String(sSystem) + "\\" + Files::Name(File) : String();
	if(!Files::Exists(Large) && Files::Exists(Origin) && FileTools::IsSameFile(File, Origin))
	{
		Large = Pair(Origin, SMALL_ENDING, LARGE_ENDING); //The project only has the small one so far, like for a form.
	}
	if(this->bLarge && EndsWith(File, SMALL_ENDING) && Files::Exists(Large))
	{
		if(!FileTools::TakeIcon(Large, this->Directory, &Path, &Why))
		{
			this->Warn(Why.Text());
			return false;
		}
		this->Paths.Add(Path);
	}
	return true;
}

void IconForm::OnBrowse(Component *pSender)
{
	OpenFileDialog Dialog;
	Dialog.SetDirectory(this->Directory.Text());
	Dialog.SetExtensions(".png");
	if(Dialog.ShowDialog(this) == DIALOG_OK && this->Take(Dialog.FileName()))
	{
		this->SetDialogResult(DIALOG_OK);
	}
}

void IconForm::OnOk(Component *pSender)
{
	const int iIcon = this->Selected();
	if(iIcon < 0)
	{
		this->Warn("Choose an icon of the list, or click Browse for a .png file.");
		return;
	}
	if(this->Take(this->Icons[iIcon].File))
	{
		this->SetDialogResult(DIALOG_OK);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
