////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROPERTYFORMS_CPP_
#define _VISUALDEV_PROPERTYFORMS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The dialogs of the forms designer, see PropertyForms.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "../../Project/CodeFile.h"
#include "../../Project/ControlTypes.h"
#include "DesignControls.h"
#include "PropertyForms.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MARGIN			12
#define BUTTONS_HEIGHT	50			//With the space around them.

LinesForm::LinesForm(const String &Title, const String &Hint, const String &Text) : DialogForm(Title.Text(), 420, 280)
{
	this->AddLabel(this, &this->HintLabel, Hint.Text(), MARGIN, MARGIN);
	this->Lines.SetBounds(MARGIN, 34, 420 - 2 * MARGIN, 280 - 34 - BUTTONS_HEIGHT);
	(void)this->Lines.LoadText(Text.Text(), Text.Length());
	this->Add(&this->Lines);
	this->AddOkCancel("OK");
	this->OkButton.SetDialogResult(DIALOG_OK);
	this->Lines.SelectAll();
	(void)this->Lines.Focus();
}

String LinesForm::Entered(void)
{
	TextDocument *pText = this->Lines.Document();
	String Value;
	for(int iLine = 0; iLine < pText->LineCount(); iLine++)
	{
		Value += iLine ? "\n" : "";
		Value += String(pText->LineText(iLine), pText->LineLength(iLine));
	}
	return Value;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ColorForm::ColorForm(const String &Title, const String &Value) : DialogForm(Title.Text(), 380, 360)
{
	const bool bFixed = Value.Text()[0] == '0';
	this->ThemeButton.SetText("Of the theme of the user");
	this->ThemeButton.SetLocation(MARGIN, MARGIN);
	this->ThemeButton.SetChecked(!bFixed);
	this->Add(&this->ThemeButton);
	this->Names.SetBounds(MARGIN + 20, 38, 380 - 2 * MARGIN - 20, 170);
	const List<String> All = DesignControls::ColorNames();
	for(uint uName = 0; uName < All.Count(); uName++)
	{
		Image *pSample = new Image();
		(void)pSample->Create(ICON_SIZE, ICON_SIZE, ARGB_OPAQUE(Theme::Color(DesignControls::ColorOf(All[uName]))));
		this->Samples.Add(pSample);
		const int iItem = this->Names.Add(All[uName].Text());
		this->Names.SetItemImage(iItem, pSample);
		if(All[uName].Is(Value.Text()))
		{
			this->Names.SetSelectedIndex(iItem);
		}
	}
	this->Names.EnsureVisible(this->Names.SelectedIndex());
	this->Names.ItemActivated.Add(this, &ColorForm::OnActivated);
	this->Add(&this->Names);
	this->FixedButton.SetText("Always the same");
	this->FixedButton.SetLocation(MARGIN, 216);
	this->FixedButton.SetChecked(bFixed);
	this->FixedButton.CheckedChanged.Add(this, &ColorForm::OnKind);
	this->Add(&this->FixedButton);
	this->Picker.SetLocation(MARGIN + 20, 244);
	this->Picker.SetColor(Theme::Color(DesignControls::ColorOf(bFixed ? Value : String("COLOR_FACE"))));
	this->Add(&this->Picker);
	this->AddOkCancel("OK");
	this->OkButton.Click.Add(this, &ColorForm::OnOk);
	this->OnKind(this);
	(void)(bFixed ? this->FixedButton : this->ThemeButton).Focus();
}

ColorForm::~ColorForm(void)
{
	for(uint uSample = 0; uSample < this->Samples.Count(); uSample++)
	{
		delete this->Samples[uSample];
	}
}

void ColorForm::OnKind(Component *pSender)
{
	this->Names.SetEnabled(!this->FixedButton.Checked());
	this->Picker.SetEnabled(this->FixedButton.Checked());
}

void ColorForm::OnActivated(Component *pSender)
{
	this->OkButton.PerformClick();
}

void ColorForm::OnOk(Component *pSender)
{
	const bool bFixed = this->FixedButton.Checked();
	if(bFixed ? !this->Picker.IsValid() : this->Names.SelectedIndex() < 0)
	{
		this->Warn(bFixed ? "Type a color like #E0E0E0, or click one." : "Choose a color of the list.");
		return;
	}
	char sColor[16];
	snprintf(sColor, sizeof(sColor), "0x%06X", this->Picker.Color());
	this->Chosen = bFixed ? sColor : this->Names.SelectedText();
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

OwnControlForm::OwnControlForm(void) : DialogForm("Control of your own", 400, 170)
{
	this->AddLabel(this, &this->ClassLabel, "Class, which inherits from Control:", MARGIN, MARGIN);
	this->AddText(this, &this->ClassBox, MARGIN, 32, 400 - 2 * MARGIN);
	this->ClassBox.TextChanged.Add(this, &OwnControlForm::OnTyped);
	this->AddLabel(this, &this->HeaderLabel, "Its header:", MARGIN, 64);
	this->AddText(this, &this->HeaderBox, MARGIN, 84, 400 - 2 * MARGIN);
	this->AddOkCancel("OK");
	this->OkButton.Click.Add(this, &OwnControlForm::OnOk);
	(void)this->ClassBox.Focus();
}

void OwnControlForm::OnTyped(Component *pSender)
{
	if(this->Suggested.Is(this->HeaderBox.Text()))
	{
		this->Suggested = this->Class().IsEmpty() ? String() : this->Class() + ".h";
		this->HeaderBox.SetText(this->Suggested.Text());
	}
}

void OwnControlForm::OnOk(Component *pSender)
{
	if(!CodeFile::IsName(this->ClassBox.Text()) || ControlTypes::Find(this->ClassBox.Text()) || this->Header().IsEmpty())
	{
		this->Warn("The class needs a name like ClockFace, that no control of the Forms library has, and its header.");
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
