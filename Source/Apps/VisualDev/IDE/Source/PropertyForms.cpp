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
#include "Common/Imaging/Icons.h"

#include "Common/BuildTools/Files.h"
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

#define ICON_ENDING		"_16.png"

static int CompareIcons(const String &First, const String &Second)
{
	return CompareNames(First.Text(), Second.Text());
}

IconForm::IconForm(const String &Value) : DialogForm("Icon", 320, 420)
{
	this->AddLabel(this, &this->FilterLabel, "Find:", MARGIN, MARGIN + 4);
	this->AddText(this, &this->Filter, MARGIN + 44, MARGIN, 320 - 2 * MARGIN - 44);
	this->Filter.TextChanged.Add(this, &IconForm::OnFilter);
	this->Icons.SetBounds(MARGIN, 44, 320 - 2 * MARGIN, 420 - 44 - BUTTONS_HEIGHT);
	this->Icons.ItemActivated.Add(this, &IconForm::OnActivated);
	this->Add(&this->Icons);
	const char *sDirectory = ::Icons::Directory();
	const List<String> Paths = sDirectory ? Files::InDirectory(sDirectory) : List<String>();
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		const String Name = Files::Name(Paths[uPath]);
		const int iEnding = InStr(ICON_ENDING, Name.Text());
		if(iEnding > 0)
		{
			this->Names.Add(Name.Start(iEnding));
		}
	}
	this->Names.Sort(CompareIcons); //The files had more behind their name: Copy1_16 comes before Copy_16.
	this->AddOkCancel("OK");
	this->OkButton.Click.Add(this, &IconForm::OnOk);
	this->Fill(Value);
	(void)this->Filter.Focus();
}

void IconForm::Fill(const String &Selected)
{
	this->Icons.Clear();
	for(uint uName = 0; uName < this->Names.Count(); uName++)
	{
		String Name;			//As the text of the filter: without capitals.
		String Wanted;
		for(const char *sText = this->Names[uName].Text(); *sText; sText++)
		{
			Name += ToUpper(*sText);
		}
		for(const char *sText = this->Filter.Text(); *sText; sText++)
		{
			if(*sText != ' ')
			{
				Wanted += (char)ToUpper(*sText);
			}
		}
		if(!Wanted.IsEmpty() && InStr(Wanted.Text(), Name.Text()) < 0)
		{
			continue;
		}
		const int iItem = this->Icons.Add(this->Names[uName].Text());
		this->Icons.SetItemImage(iItem, ::Icons::Get(this->Names[uName].Text()));
		if(this->Names[uName].Is(Selected.Text()))
		{
			this->Icons.SetSelectedIndex(iItem);
		}
	}
	if(this->Icons.SelectedIndex() < 0 && this->Icons.Count() && !Selected.IsEmpty())
	{
		this->Icons.SetSelectedIndex(0);
	}
	this->Icons.EnsureVisible(this->Icons.SelectedIndex());
}

void IconForm::OnFilter(Component *pSender)
{
	const String Now(this->Icons.SelectedText());
	this->Fill(Now.IsEmpty() ? String("?") : Now); //Or the first one, for Enter.
}

void IconForm::OnActivated(Component *pSender)
{
	this->OkButton.PerformClick();
}

void IconForm::OnOk(Component *pSender)
{
	if(this->Icons.SelectedIndex() < 0)
	{
		this->Warn("Choose an icon of the list.");
		return;
	}
	this->SetDialogResult(DIALOG_OK);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

ShortcutBox::ShortcutBox(void)
{
	this->SetTabStop(true);
	this->SetBackColor(COLOR_CONTENT);
}

void ShortcutBox::OnPaint(Painter *pPainter)
{
	Control::OnPaint(pPainter);
	pPainter->DrawRect(0, 0, this->iWidth, this->iHeight, this->ShowsFocus() ? COLOR_SELECT : COLOR_BORDER);
	const bool bNone = !this->Text()[0];
	pPainter->DrawTextAligned(Rect(4, (this->iHeight - Painter::LineHeight()) / 2, this->iWidth - 8, Painter::LineHeight()), bNone ? "None" : this->Text(),
		bNone ? COLOR_GRAY_TEXT : this->ForeColor(), TEXTALIGN_CENTER);
}

//These work in the dialog as always. With Ctrl or Alt they can be a shortcut.
bool ShortcutBox::TakesKey(const KEYPRESS *pKey)
{
	const bool bDialog = pKey->uKey == KEY_ESCAPE || pKey->uKey == KEY_RETURN || pKey->uKey == KEY_TAB;
	return !bDialog || (pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT));
}

bool ShortcutBox::OnKeyDown(const KEYPRESS *pKey)
{
	if(!this->TakesKey(pKey))
	{
		return false;
	}
	MenuItem Item("");			//It knows how a shortcut is displayed.
	char sText[24];
	Item.SetShortcut(pKey->uKey, pKey->uModifiers);
	Item.ShortcutText(sText);
	String Name;
	String Ignored;
	if(ControlTypes::ReadShortcut(sText, &Name, &Ignored))
	{
		this->SetText(Name.Text());
	}
	return true;
}

void ShortcutBox::OnTextChanged(void)
{
	this->Invalidate();
	Control::OnTextChanged();
}

ShortcutForm::ShortcutForm(const String &Value) : DialogForm("Shortcut", 340, 140)
{
	this->AddLabel(this, &this->HintLabel, "Press the keys, like Ctrl+S or F5:", MARGIN, MARGIN);
	this->Keys.SetBounds(MARGIN, 36, 340 - 2 * MARGIN, 32);
	this->Keys.SetText(Value.Text());
	this->Add(&this->Keys);
	this->AddButton(&this->NoneButton, "&None", 2);
	this->NoneButton.Click.Add(this, &ShortcutForm::OnNone);
	this->AddOkCancel("OK");
	this->OkButton.SetDialogResult(DIALOG_OK);
	(void)this->Keys.Focus();
}

void ShortcutForm::OnNone(Component *pSender)
{
	this->Keys.SetText("");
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
