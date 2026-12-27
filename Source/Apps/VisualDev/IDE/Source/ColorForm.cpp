////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_COLORFORM_CPP_
#define _VISUALDEV_COLORFORM_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ColorForm, see ColorForm.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "DesignControls.h"
#include "ColorForm.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ColorForm::ColorForm(const String &Title, const String &Value)
{
	const bool bFixed = Value.Text()[0] == '0';
	this->SetText(Title.Text());
	this->ThemeButton.SetChecked(!bFixed);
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
	this->FixedButton.SetChecked(bFixed);
	this->Picker.SetColor(Theme::Color(DesignControls::ColorOf(bFixed ? Value : String("COLOR_FACE"))));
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
#endif
