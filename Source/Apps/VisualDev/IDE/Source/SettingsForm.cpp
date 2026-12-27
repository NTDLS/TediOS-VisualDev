////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_SETTINGSFORM_CPP_
#define _VISUALDEV_SETTINGSFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SettingsForm, see SettingsForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "SettingsForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

String SettingsForm::JoinList(const List<String> &Items)
{
	String Out;
	for(uint uItem = 0; uItem < Items.Count(); uItem++)
	{
		Out += uItem ? "; " : "";
		Out += Items[uItem];
	}
	return Out;
}

List<String> SettingsForm::SplitList(const char *sText, bool bPaths)
{
	List<String> Out;
	String Item;
	for(;; sText++)
	{
		if(*sText == ';' || *sText == '\0')
		{
			while(Item.Last() == ' ')
			{
				Item = Item.Start(Item.Length() - 1);
			}
			if(!Item.IsEmpty())
			{
				Out.Add(Item);
			}
			Item = String();
			if(!*sText)
			{
				return Out;
			}
		}
		else if(*sText != ' ' || !Item.IsEmpty())
		{
			Item += (bPaths && *sText == '/') ? '\\' : *sText;
		}
	}
}

SettingsForm::SettingsForm(Project *pProject)
{
	this->pProject = pProject;
	this->Configurations = pProject->Configurations;
	this->uCurrent = pProject->ConfigurationIndex();
	this->bFilling = false;
	this->SetText((pProject->Name + " properties").Text());
	this->NameBox.SetText(pProject->Name.Text());
	this->IntermediateBox.SetText(pProject->Intermediate.Text());
	this->ArgumentsBox.SetText(pProject->Arguments.Text());
	this->SystemBox.SetChecked(pProject->bSystem);
	this->HeadersBox.SetText(JoinList(pProject->Headers).Text());
	this->DefinesBox.SetText(JoinList(pProject->Defines).Text());
	this->CompilerBox.SetText(pProject->CompilerOptions.Text());
	this->LibrariesBox.SetText(JoinList(pProject->Libraries).Text());
	this->DirectoriesBox.SetText(JoinList(pProject->LibraryDirectories).Text());
	this->LinkerBox.SetText(pProject->LinkerOptions.Text());
	this->IgnoredBox.SetText(JoinList(pProject->Ignored).Text());
	this->ExcludedBox.SetText(JoinList(pProject->Excluded).Text());
	this->LinksBox.SetText(JoinList(pProject->Links).Text());
	int iStandard = -1;
	for(int iItem = 0; iItem < this->StandardBox.Count(); iItem++)
	{
		iStandard = pProject->Standard.Is(this->StandardBox.ItemText(iItem)) ? iItem : iStandard;
	}
	//Another one was written in the file.
	this->StandardBox.SetSelectedIndex((iStandard >= 0) ? iStandard : this->StandardBox.Add(pProject->Standard.Text()));
	this->WarningsBox.SetChecked(pProject->bWarnings);
	this->ShowConfigurations();
	(void)this->OutputBox.Focus();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The configurations.

void SettingsForm::ShowConfigurations(void)
{
	this->bFilling = true;
	this->ConfigurationBox.Clear();
	for(uint uConfiguration = 0; uConfiguration < this->Configurations.Count(); uConfiguration++)
	{
		(void)this->ConfigurationBox.Add(this->Configurations[uConfiguration].Name.Text());
	}
	this->ConfigurationBox.SetSelectedIndex(this->uCurrent);
	this->bFilling = false;
	this->RemoveButton.SetEnabled(this->Configurations.Count() > 1);
	this->ShowConfiguration();
}

void SettingsForm::ShowConfiguration(void)
{
	const ProjectConfiguration &How = this->Configurations[this->uCurrent];
	this->OutputBox.SetText(How.Output.Text());
	this->OptimizeBox.SetSelectedIndex(How.eOptimize);
	this->DebugBox.SetChecked(How.bDebug);
	this->OwnDefinesBox.SetText(JoinList(How.Defines).Text());
	this->OwnCompilerBox.SetText(How.CompilerOptions.Text());
	this->OwnLinkerBox.SetText(How.LinkerOptions.Text());
}

bool SettingsForm::TakeConfiguration(void)
{
	const List<String> Output = SplitList(this->OutputBox.Text(), true);
	const String Extension = Output.Count() ? Files::Extension(Output[0]) : String();
	if(Output.Count() != 1 || (!Extension.IsSameName(APPLICATION_EXTENSION) && !Extension.IsSameName(PROJECT_LIBRARY)))
	{
		this->Pages.SetSelectedIndex(0);
		this->Warn("The configuration needs an output that ends in .bxe or .bxl.");
		return false;
	}
	ProjectConfiguration *pHow = &this->Configurations[this->uCurrent];
	pHow->Output = Output[0];
	pHow->eOptimize = (OPTIMIZE)this->OptimizeBox.SelectedIndex();
	pHow->bDebug = this->DebugBox.Checked();
	pHow->Defines = SplitList(this->OwnDefinesBox.Text(), false);
	pHow->CompilerOptions = this->OwnCompilerBox.Text();
	pHow->LinkerOptions = this->OwnLinkerBox.Text();
	return true;
}

void SettingsForm::OnConfiguration(Component *pSender)
{
	const int iNew = this->ConfigurationBox.SelectedIndex();
	if(this->bFilling || iNew < 0 || iNew == (int)this->uCurrent)
	{
		return;
	}
	if(this->TakeConfiguration())
	{
		this->uCurrent = iNew;
		this->ShowConfiguration();
		return;
	}
	this->bFilling = true;
	this->ConfigurationBox.SetSelectedIndex(this->uCurrent);
	this->bFilling = false;
}

//A copy of the one that is displayed, with an output directory of its own.
void SettingsForm::OnNew(Component *pSender)
{
	char sName[64] = "";
	if(!this->TakeConfiguration() || !InputBox::Show(this, "New configuration", "Name, like Profile:", sName, sizeof(sName)) || !sName[0])
	{
		return;
	}
	//It is also the name of a directory.
	for(const char *sText = sName; *sText; sText++)
	{
		if(IndexOf("\\/:*?\"<>|.", *sText) >= 0)
		{
			this->Warn("The name is also that of a directory: use letters and digits.");
			return;
		}
	}
	for(uint uConfiguration = 0; uConfiguration < this->Configurations.Count(); uConfiguration++)
	{
		if(this->Configurations[uConfiguration].Name.IsSameName(sName))
		{
			this->Warn("There is a configuration with this name already.");
			return;
		}
	}
	ProjectConfiguration New = this->Configurations[this->uCurrent];
	New.Name = sName;
	New.Output = String("Bin\\") + sName + "\\" + Files::Name(New.Output);
	this->Configurations.Add(New);
	this->uCurrent = this->Configurations.Count() - 1;
	this->ShowConfigurations();
}

void SettingsForm::OnRemove(Component *pSender)
{
	if(this->Configurations.Count() < 2 || MessageBox::Show(this, (String("Remove the configuration ") + this->Configurations[this->uCurrent].Name + "?").Text(),
		this->Text(), MB_OKCANCEL, ICON_QUESTION) != DIALOG_OK)
	{
		return;
	}
	List<ProjectConfiguration> Rest;
	for(uint uConfiguration = 0; uConfiguration < this->Configurations.Count(); uConfiguration++)
	{
		if(uConfiguration != this->uCurrent)
		{
			Rest.Add(this->Configurations[uConfiguration]);
		}
	}
	this->Configurations = Rest;
	this->uCurrent = 0;
	this->ShowConfigurations();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void SettingsForm::OnPage(Component *pSender)
{
	Panel *pPages[] = { &this->ConfigurationPage, &this->GeneralPage, &this->CompilerPage, &this->LinkerPage, &this->FilesPage };
	for(int iPage = 0; iPage < (int)(sizeof(pPages) / sizeof(pPages[0])); iPage++)
	{
		pPages[iPage]->SetVisible(iPage == this->Pages.SelectedIndex());
	}
}

void SettingsForm::OnOk(Component *pSender)
{
	const List<String> Intermediate = SplitList(this->IntermediateBox.Text(), true);
	if(!this->TakeConfiguration())
	{
		return;
	}
	if(!this->NameBox.Text()[0] || Intermediate.Count() != 1)
	{
		this->Pages.SetSelectedIndex(1);
		this->Warn("The project needs a name, and a directory for the objects.");
		return;
	}
	const String Selected = this->pProject->Configuration().Name;
	this->pProject->Configurations = this->Configurations;
	(void)this->pProject->SelectConfiguration(Selected);
	this->pProject->Name = this->NameBox.Text();
	this->pProject->Intermediate = Intermediate[0];
	this->pProject->Arguments = this->ArgumentsBox.Text();
	this->pProject->bSystem = this->SystemBox.Checked();
	this->pProject->Headers = SplitList(this->HeadersBox.Text(), true);
	this->pProject->Defines = SplitList(this->DefinesBox.Text(), false);
	this->pProject->Standard = this->StandardBox.SelectedText();
	this->pProject->bWarnings = this->WarningsBox.Checked();
	this->pProject->CompilerOptions = this->CompilerBox.Text();
	this->pProject->Libraries = SplitList(this->LibrariesBox.Text(), false);
	this->pProject->LibraryDirectories = SplitList(this->DirectoriesBox.Text(), true);
	this->pProject->LinkerOptions = this->LinkerBox.Text();
	this->pProject->Ignored = SplitList(this->IgnoredBox.Text(), true);
	this->pProject->Excluded = SplitList(this->ExcludedBox.Text(), true);
	this->pProject->Links = SplitList(this->LinksBox.Text(), true);
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
