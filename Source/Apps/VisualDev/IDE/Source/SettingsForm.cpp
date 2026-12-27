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

//"A; B" in a text box is a list in the project.
static String JoinList(const List<String> &Items)
{
	String Out;
	for(uint uItem = 0; uItem < Items.Count(); uItem++)
	{
		Out += uItem ? "; " : "";
		Out += Items[uItem];
	}
	return Out;
}

static List<String> SplitList(const char *sText, bool bPaths)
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
	this->NameBox.SetText(pProject->Name.Text());
	this->OutputBox.SetText(pProject->Output.Text());
	this->IntermediateBox.SetText(pProject->Intermediate.Text());
	this->ArgumentsBox.SetText(pProject->Arguments.Text());
	this->HeadersBox.SetText(JoinList(pProject->Headers).Text());
	this->DefinesBox.SetText(JoinList(pProject->Defines).Text());
	this->CompilerBox.SetText(pProject->CompilerOptions.Text());
	this->LibrariesBox.SetText(JoinList(pProject->Libraries).Text());
	this->DirectoriesBox.SetText(JoinList(pProject->LibraryDirectories).Text());
	this->LinkerBox.SetText(pProject->LinkerOptions.Text());
	int iStandard = -1;
	for(int iItem = 0; iItem < this->StandardBox.Count(); iItem++)
	{
		iStandard = pProject->Standard.Is(this->StandardBox.ItemText(iItem)) ? iItem : iStandard;
	}
	//Another one was written in the file.
	this->StandardBox.SetSelectedIndex((iStandard >= 0) ? iStandard : this->StandardBox.Add(pProject->Standard.Text()));
	this->OptimizeBox.SetSelectedIndex(pProject->eOptimize);
	this->WarningsBox.SetChecked(pProject->bWarnings);
	this->DebugBox.SetChecked(pProject->bDebug);
	(void)this->NameBox.Focus();
}

void SettingsForm::OnPage(Component *pSender)
{
	const int iPage = this->Pages.SelectedIndex();
	this->GeneralPage.SetVisible(iPage == 0);
	this->CompilerPage.SetVisible(iPage == 1);
	this->LinkerPage.SetVisible(iPage == 2);
}

void SettingsForm::OnOk(Component *pSender)
{
	const List<String> Output = SplitList(this->OutputBox.Text(), true);
	const List<String> Intermediate = SplitList(this->IntermediateBox.Text(), true);
	const String Extension = Output.Count() ? Files::Extension(Output[0]) : String();
	if(!this->NameBox.Text()[0] || Intermediate.Count() != 1 || Output.Count() != 1
		|| (!Extension.IsSameName(APPLICATION_EXTENSION) && !Extension.IsSameName(PROJECT_LIBRARY)))
	{
		this->Pages.SetSelectedIndex(0);
		this->Warn("The project needs a name, an output that ends in .bxe or .bxl, and a directory for the objects.");
		return;
	}
	this->pProject->Name = this->NameBox.Text();
	this->pProject->Output = Output[0];
	this->pProject->Intermediate = Intermediate[0];
	this->pProject->Arguments = this->ArgumentsBox.Text();
	this->pProject->Headers = SplitList(this->HeadersBox.Text(), true);
	this->pProject->Defines = SplitList(this->DefinesBox.Text(), false);
	this->pProject->Standard = this->StandardBox.SelectedText();
	this->pProject->eOptimize = (OPTIMIZE)this->OptimizeBox.SelectedIndex();
	this->pProject->bWarnings = this->WarningsBox.Checked();
	this->pProject->bDebug = this->DebugBox.Checked();
	this->pProject->CompilerOptions = this->CompilerBox.Text();
	this->pProject->Libraries = SplitList(this->LibrariesBox.Text(), false);
	this->pProject->LibraryDirectories = SplitList(this->DirectoriesBox.Text(), true);
	this->pProject->LinkerOptions = this->LinkerBox.Text();
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
