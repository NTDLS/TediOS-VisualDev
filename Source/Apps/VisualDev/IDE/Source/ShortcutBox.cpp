////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_SHORTCUTBOX_CPP_
#define _VISUALDEV_SHORTCUTBOX_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ShortcutBox, see ShortcutBox.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "Common/FormFiles/ControlTypes.h"
#include "ShortcutBox.h"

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

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
