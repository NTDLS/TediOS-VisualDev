////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OPTIONSFORM_CPP_
#define _VISUALDEV_OPTIONSFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    OptionsForm, see OptionsForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"

#include "OptionsForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_FONTS		64
#define SYSTEM_NAME		"System"	//The first one of the fonts and of the sizes.

static const char gSample[] =
	"//The example has all of these options.\n"
	"class Greeter : public Form {\n"
	"public:\n"
	"\tvoid Greet(const char *sName)\n"
	"\t{\n"
	"\t\tfor(int iTime = 0; iTime < 3; iTime++)\n"
	"\t\t{\n"
	"\t\t\tprintf(\"Hello %s, for the time number %d. This line is so long that it can be wrapped.\\n\", sName, iTime);\n"
	"\t\t}\n"
	"\t}\n"
	"};\n";

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static String NumberText(int iNumber)
{
	char sText[16];
	snprintf(sText, sizeof(sText), "%d", iNumber);
	return sText;
}

OptionsForm::OptionsForm(const Options &Now)
{
	static const int gSizes[] = { 8, 9, 10, 11, 12, 13, 14, 16, 18, 20, 24, 28, 36 };
	this->Current = Now;
	this->bFilling = true;
	this->FillFonts();
	(void)this->SizeBox.Add(SYSTEM_NAME);
	for(uint uSize = 0; uSize < sizeof(gSizes) / sizeof(gSizes[0]); uSize++)
	{
		(void)this->SizeBox.Add(NumberText(gSizes[uSize]).Text());
	}
	(void)this->Sample.SetLanguage("cpp");
	(void)this->Sample.LoadText(gSample, sizeof(gSample) - 1);
	this->Show();
	(void)this->FontBox.Focus();
}

//Those with a fixed width: columns do not fit with the others.
void OptionsForm::FillFonts(void)
{
	FONTINFO Infos[MAX_FONTS];
	(void)this->FontBox.Add(SYSTEM_NAME);
	const uint uFonts = Font::List(Infos, MAX_FONTS);
	for(uint uFont = 0; uFont < uFonts; uFont++)
	{
		if(Infos[uFont].bFixedWidth)
		{
			(void)this->FontBox.Add(Infos[uFont].sName);
		}
	}
}

//Selects the item with this text. If there is none, because someone has changed the file, it is added.
static void Choose(ComboBox *pBox, const String &Text)
{
	const int iItem = pBox->IndexOf(Text.Text());
	pBox->SetSelectedIndex((iItem >= 0) ? iItem : pBox->Add(Text.Text()));
}

void OptionsForm::Show(void)
{
	this->bFilling = true;
	Choose(&this->FontBox, this->Current.FontName.IsEmpty() ? String(SYSTEM_NAME) : this->Current.FontName);
	Choose(&this->SizeBox, this->Current.iFontSize ? NumberText(this->Current.iFontSize) : String(SYSTEM_NAME));
	Choose(&this->TabBox, NumberText(this->Current.iTabSize));
	Choose(&this->RulerBox, this->Current.iRuler ? NumberText(this->Current.iRuler) : String("None"));
	this->BoldBox.SetChecked(this->Current.bBold);
	this->OutputFontBox.SetChecked(this->Current.bOutputFont);
	this->SpacesBox.SetChecked(this->Current.bSpaces);
	this->NumbersBox.SetChecked(this->Current.bLineNumbers);
	this->FoldingBox.SetChecked(this->Current.bFolding);
	this->CursorLineBox.SetChecked(this->Current.bCursorLine);
	this->WrapBox.SetChecked(this->Current.bWrap);
	this->WhiteSpaceBox.SetChecked(this->Current.bWhiteSpace);
	this->GuidesBox.SetChecked(this->Current.bGuides);
	this->AutomaticBox.SetChecked(this->Current.bAutomatic);
	this->CheckingBox.SetChecked(this->Current.bChecking);
	this->DescribingBox.SetChecked(this->Current.bDescribing);
	this->TrimBox.SetChecked(this->Current.bTrim);
	this->OpenLastBox.SetChecked(this->Current.bOpenLast);
	this->ShowOutputBox.SetChecked(this->Current.bShowOutput);
	this->ShowErrorsBox.SetChecked(this->Current.bShowErrors);
	this->bFilling = false;
	this->ShowSample();
}

void OptionsForm::Take(void)
{
	this->Current.FontName = (this->FontBox.SelectedIndex() > 0) ? this->FontBox.SelectedText() : "";
	this->Current.iFontSize = atoi(this->SizeBox.SelectedText());	//0 for a word.
	this->Current.iTabSize = atoi(this->TabBox.SelectedText());
	this->Current.iRuler = atoi(this->RulerBox.SelectedText());
	this->Current.bBold = this->BoldBox.Checked();
	this->Current.bOutputFont = this->OutputFontBox.Checked();
	this->Current.bSpaces = this->SpacesBox.Checked();
	this->Current.bLineNumbers = this->NumbersBox.Checked();
	this->Current.bFolding = this->FoldingBox.Checked();
	this->Current.bCursorLine = this->CursorLineBox.Checked();
	this->Current.bWrap = this->WrapBox.Checked();
	this->Current.bWhiteSpace = this->WhiteSpaceBox.Checked();
	this->Current.bGuides = this->GuidesBox.Checked();
	this->Current.bAutomatic = this->AutomaticBox.Checked();
	this->Current.bChecking = this->CheckingBox.Checked();
	this->Current.bDescribing = this->DescribingBox.Checked();
	this->Current.bTrim = this->TrimBox.Checked();
	this->Current.bOpenLast = this->OpenLastBox.Checked();
	this->Current.bShowOutput = this->ShowOutputBox.Checked();
	this->Current.bShowErrors = this->ShowErrorsBox.Checked();
}

void OptionsForm::ShowSample(void)
{
	this->Current.Apply(&this->Sample, "cpp");
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void OptionsForm::OnPage(Component *pSender)
{
	Panel *pPages[] = { &this->EditorPage, &this->CodePage, &this->EnvironmentPage };
	for(int iPage = 0; iPage < (int)(sizeof(pPages) / sizeof(pPages[0])); iPage++)
	{
		pPages[iPage]->SetVisible(iPage == this->Pages.SelectedIndex());
	}
}

void OptionsForm::OnChanged(Component *pSender)
{
	if(!this->bFilling)
	{
		this->Take();
		this->ShowSample();
	}
}

void OptionsForm::OnDefaults(Component *pSender)
{
	this->Current = Options();
	this->Show();
}

void OptionsForm::OnOk(Component *pSender)
{
	if(!this->Current.FontName.IsEmpty() && !this->Current.CodeFont())
	{
		this->Pages.SetSelectedIndex(0);
		this->Warn("This font could not be loaded.");
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
