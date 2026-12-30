////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FORMDESIGNERPARTS_CPP_
#define _VISUALDEV_FORMDESIGNERPARTS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FormDesigner, see FormDesigner.h: the items of menus, the buttons of a ToolBar, the panels of a StatusBar and the columns of a list.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Utf8.H"
#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/FormFiles/CodeFile.h"
#include "IconForm.h"
#include "FormDesigner.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MIN_BOX_WIDTH		90
#define COLUMN_WIDTH		"100"		//Of a new column. The first one gets what the others leave.

FormItem *FormDesigner::SelectedPart(void)
{
	FormItem *pItem = (this->Selection().Count() == 1) ? this->Form.Find(this->Selection()[0].Text()) : NULL;
	return (pItem && pItem->bPart) ? pItem : NULL;
}

const Image *FormDesigner::PictureOf(const FormItem &Item)
{
	const Image *pOwn = this->FindImage(Item.Value("Image"));
	return pOwn ? pOwn : this->FindIcon(Item.Value("Icon"));
}

//Of an icon like "Icons/SaveAs_16.png": "Save as".
static String WordsOf(const String &Path)
{
	const String Name = IconForm::NameOf(Path);
	String Words;
	for(const char *sText = Name.Text(); *sText; sText++)
	{
		const bool bCapital = *sText >= 'A' && *sText <= 'Z' && !Words.IsEmpty();
		Words += bCapital ? " " : "";
		Words += bCapital ? (char)(*sText - 'A' + 'a') : *sText;
	}
	return Words;
}

//Its name in the code, from its text: "Save &as..." of an item is SaveAsItem.
String FormDesigner::PartName(const FormItem &Part, const String &Text)
{
	static const struct { const char *sType; const char *sEnd; } gEnds[] = { { "Menu", "Menu" }, { "MenuItem", "Item" }, { "ToolBarButton", "Button" },
		{ "StatusBarPanel", "Panel" }, { "ListViewColumn", "Column" }, { "TreeListColumn", "Column" } };
	String End = Part.Type;
	for(uint uType = 0; uType < sizeof(gEnds) / sizeof(gEnds[0]); uType++)
	{
		End = Part.Type.Is(gEnds[uType].sType) ? String(gEnds[uType].sEnd) : End;
	}
	String Name;
	bool bStart = true;
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		const bool bLetter = CodeFile::IsLetter(*sText) && *sText > 0 && *sText != '_';
		if(bLetter || (CodeFile::IsDigit(*sText) && !Name.IsEmpty()))
		{
			Name += bStart ? ToUpper(*sText) : *sText;
			bStart = false;
		}
		else if(*sText != '&' && *sText != '\'')
		{
			bStart = true;
		}
	}
	const bool bNumber = Name.IsEmpty();
	Name += End;
	String Ignored;
	if(!bNumber && !this->Form.Find(Name.Text()) && this->Form.CheckName(Name, Part.Type, &Ignored))
	{
		return Name;
	}
	for(uint uNumber = bNumber ? 1 : 2; ; uNumber++)
	{
		char sNumber[16];
		snprintf(sNumber, sizeof(sNumber), "%u", uNumber);
		if(!this->Form.Find((Name + sNumber).Text()))
		{
			return Name + sNumber;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//New ones.

void FormDesigner::AddPart(const String &Owner, uint uPlace, FormItem New)
{
	FormItem *pOwner = this->Form.Find(Owner.Text());
	if(!pOwner)
	{
		return; //It is gone, by an undo.
	}
	const CONTROLTYPE *pType = FormFile::TypeOf(*pOwner);
	New.bPart = true;
	New.Type = New.Type.IsEmpty() ? String(pType->sPart) : New.Type;
	New.Name = this->PartName(New, New.Type.Is(TYPE_SEPARATOR) ? String() : New.Type.Is("ToolBarButton") ? IconForm::NameOf(New.Value("Icon")) : New.Value("Text"));
	if(ControlTypes::FindProperty(FormFile::TypeOf(New), "Width") && !New.Type.Is("StatusBarPanel") && pOwner->Children.Count())
	{
		New.Set("Width", COLUMN_WIDTH);
	}
	pOwner->Children.Insert((uPlace < pOwner->Children.Count()) ? uPlace : pOwner->Children.Count(), New);
	this->Commit();
	this->Select(New.Name);
}

//A button by its picture. False if the user does not want one.
bool FormDesigner::AskButton(FormItem *pButton)
{
	const String Old = pButton->Value("Icon");
	IconForm Dialog(this->Directory(), Old);
	if(Dialog.ShowDialog(this->FindForm()) != DIALOG_OK)
	{
		return false;
	}
	//A hint of the user stays.
	if(pButton->Value("Hint").IsEmpty() || pButton->Value("Hint").Is(WordsOf(Old).Text()))
	{
		pButton->Set("Hint", WordsOf(Dialog.Chosen()));
	}
	pButton->Set("Icon", Dialog.Chosen());
	pButton->Set("Image", String());
	return true;
}

void FormDesigner::NewPart(const DESIGNPART &Place)
{
	FormItem New;
	New.bPart = true;
	New.Type = Place.pOwnerType->sPart;
	if(New.Type.Is("ToolBarButton"))
	{
		if(this->AskButton(&New))
		{
			this->AddPart(Place.Owner, Place.uIndex, New);
		}
	}
	else if(New.Type.Is("StatusBarPanel"))
	{
		this->AddPart(Place.Owner, Place.uIndex, New);
	}
	else{
		this->StartEdit(Place, String());
	}
}

//Before the selected one.
void FormDesigner::InsertPart(bool bSeparator)
{
	const FormItem *pPart = this->SelectedPart();
	uint uIndex = 0;
	const FormItem *pOwner = pPart ? this->Form.ParentOf(pPart->Name.Text(), &uIndex) : NULL;
	const CONTROLTYPE *pType = pOwner ? FormFile::TypeOf(*pOwner) : NULL;
	if(!pOwner || (bSeparator && !pType->bSeparators) || (pType->uMaxParts && pOwner->Children.Count() >= pType->uMaxParts))
	{
		return;
	}
	FormItem New;
	New.bPart = true;
	New.Type = bSeparator ? TYPE_SEPARATOR : pType->sPart;
	const bool bText = !bSeparator && ControlTypes::FindProperty(FormFile::TypeOf(New), "Text") && !New.Type.Is("StatusBarPanel");
	if(bText)
	{
		New.Set("Text", "New");
	}
	if(!New.Type.Is("ToolBarButton") || this->AskButton(&New))
	{
		this->AddPart(pOwner->Name, uIndex, New);
		if(bText)
		{
			this->EditPart();
			this->bNameByText = this->bEditing;
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Typing its text.

void FormDesigner::StartEdit(const DESIGNPART &Part, const String &Text)
{
	const int iHeight = (Part.rArea.iHeight > Painter::LineHeight() + 4) ? Part.rArea.iHeight : Painter::LineHeight() + 4;
	const int iWidth = (Part.rArea.iWidth > MIN_BOX_WIDTH) ? Part.rArea.iWidth : MIN_BOX_WIDTH;
	const int iOldX = this->HBar.Value();
	const int iOldY = this->VBar.Value();
	this->ScrollTo(Rect(Part.rArea.iX, Part.rArea.iY, iWidth, iHeight));
	this->EditOwner = Part.Owner;
	this->EditName = Part.Name;
	this->uEditPlace = Part.uIndex;
	this->PartBox.SetBounds(this->Surface.Left() + Part.rArea.iX + iOldX - this->HBar.Value(),
		this->Surface.Top() + Part.rArea.iY + iOldY - this->VBar.Value(), iWidth, iHeight);
	this->PartBox.SetText(Text.Text());
	this->PartBox.SetVisible(true);
	this->bEditing = true;
	this->bNameByText = false;
	(void)this->PartBox.Focus();
	this->PartBox.SelectAll();
}

//Of the selected one. uFirst is the character that the user has typed already, 0 for the text that it has.
void FormDesigner::EditPart(uint uFirst)
{
	FormItem *pPart = this->SelectedPart();
	DESIGNPART Part;
	if(!pPart || !this->Surface.Parts.Find(pPart->Name, &Part))
	{
		return;
	}
	if(pPart->Type.Is("ToolBarButton") && !uFirst)
	{
		if(this->AskButton(pPart))
		{
			this->Commit();
		}
		return;
	}
	if(ControlTypes::FindProperty(FormFile::TypeOf(*pPart), "Text"))
	{
		char sFirst[UTF8_MAX_BYTES];
		const uint uBytes = uFirst ? Utf8Encode(uFirst, sFirst) : 0;
		this->StartEdit(Part, uFirst ? String(sFirst, uBytes) : pPart->Value("Text"));
		if(uFirst)
		{
			this->PartBox.Select(uBytes, 0);
		}
	}
}

//The line "Type here" of this menu, or of what is selected.
void FormDesigner::EditNew(const String &Owner)
{
	DESIGNPART Place;
	if(this->Surface.Parts.FindNew(Owner, &Place))
	{
		this->NewPart(Place);
	}
}

void FormDesigner::StopEdit(void)
{
	const bool bFocused = this->PartBox.Focused();
	this->bEditing = false; //First: hiding the box takes the focus away from it.
	this->PartBox.SetVisible(false);
	if(bFocused)
	{
		this->FocusSurface();
	}
}

void FormDesigner::OnEditStopped(Component *pSender)
{
	if(this->bEditing)
	{
		this->StopEdit();
	}
}

void FormDesigner::OnEdited(Component *pSender)
{
	if(!this->bEditing)
	{
		return;
	}
	const bool bEnter = this->PartBox.Focused(); //Otherwise a click somewhere else: that decides what is next.
	const String Text(this->PartBox.Text());
	this->StopEdit();
	if(!this->EditName.IsEmpty())
	{
		FormItem *pPart = this->Form.Find(this->EditName.Text());
		if(pPart && !pPart->Value("Text").Is(Text.Text()))
		{
			pPart->Set("Text", Text);
			const String Name = this->bNameByText ? this->PartName(*pPart, Text) : pPart->Name; //Nothing uses the name of a new one yet.
			pPart->Name = Name;
			this->Commit();
			this->Select(Name);
		}
		return;
	}
	if(Text.IsEmpty())
	{
		return;
	}
	FormItem New;
	const FormItem *pOwner = this->Form.Find(this->EditOwner.Text());
	const bool bSeparator = Text.Is("-") && pOwner && FormFile::TypeOf(*pOwner)->bSeparators;
	New.bPart = true;
	New.Type = bSeparator ? TYPE_SEPARATOR : pOwner ? FormFile::TypeOf(*pOwner)->sPart : "";
	if(!bSeparator)
	{
		New.Set("Text", Text);
	}
	const String Owner = this->EditOwner;
	this->AddPart(Owner, this->uEditPlace, New);
	if(bEnter && this->SelectedPart())
	{
		//A new menu needs items, and after an item comes the next one.
		this->EditNew(New.Type.Is("Menu") ? this->Selection()[0] : Owner);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Moving them.

void FormDesigner::MovePart(const String &Name, const String &Owner, uint uPlace)
{
	uint uIndex = 0;
	FormItem *pOld = this->Form.ParentOf(Name.Text(), &uIndex);
	const FormItem *pNew = this->Form.Find(Owner.Text());
	if(!pOld || !pNew)
	{
		return;
	}
	uPlace -= (pOld == pNew && uIndex < uPlace) ? 1 : 0;
	if(pOld == pNew && uIndex == uPlace)
	{
		return;
	}
	const FormItem Moved = pOld->Children[uIndex];
	pOld->Children.Remove(uIndex);
	FormItem *pTarget = this->Form.Find(Owner.Text()); //It can be somewhere else now.
	pTarget->Children.Insert((uPlace < pTarget->Children.Count()) ? uPlace : pTarget->Children.Count(), Moved);
	this->Commit();
}

void FormDesigner::StepPart(int iStep)
{
	const FormItem *pPart = this->SelectedPart();
	uint uIndex = 0;
	const FormItem *pOwner = pPart ? this->Form.ParentOf(pPart->Name.Text(), &uIndex) : NULL;
	const int iNew = (int)uIndex + iStep;
	if(pOwner && iNew >= 0 && iNew < (int)pOwner->Children.Count())
	{
		this->MovePart(pPart->Name, pOwner->Name, (iStep > 0) ? iNew + 1 : iNew);
	}
}

void FormDesigner::DeletePart(void)
{
	const FormItem *pPart = this->SelectedPart();
	uint uIndex = 0;
	FormItem *pOwner = pPart ? this->Form.ParentOf(pPart->Name.Text(), &uIndex) : NULL;
	if(!pOwner)
	{
		return;
	}
	pOwner->Children.Remove(uIndex);
	//The next one, so that the menu stays open.
	const uint uLeft = pOwner->Children.Count();
	const String Next = uLeft ? pOwner->Children[(uIndex < uLeft) ? uIndex : uLeft - 1].Name : pOwner->Name;
	this->Commit();
	this->Select(Next);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The clipboard. A copy of a part is the control with only that part, and PARTS_NOTE.

void FormDesigner::CopyPart(FormFile *pOut)
{
	const FormItem *pPart = this->SelectedPart();
	uint uIgnored = 0;
	const FormItem *pOwner = this->Form.ParentOf(pPart->Name.Text(), &uIgnored);
	FormItem Holder;
	Holder.Name = pOwner->bPart ? String("Items") : pOwner->Name;
	Holder.Type = pOwner->bPart ? String("ContextMenu") : pOwner->Type;
	Holder.Note = PARTS_NOTE;
	Holder.Children.Add(*pPart);
	pOut->Form.Children.Add(Holder);
}

//False if these are no parts, or nothing is selected that can have them: then they are pasted as a control.
bool FormDesigner::PasteParts(const FormFile &Pasted)
{
	const FormItem *pHolder = (Pasted.Form.Children.Count() == 1) ? &Pasted.Form.Children[0] : NULL;
	if(!pHolder || !pHolder->Note.Is(PARTS_NOTE) || !pHolder->Children.Count() || this->Selection().Count() != 1)
	{
		return false;
	}
	//Into what is selected, or after it.
	uint uPlace = 0;
	FormItem *pTarget = this->Form.Find(this->Selection()[0].Text());
	if(pTarget->Type.Is("MenuItem") || !DesignParts::Accepts(FormFile::TypeOf(*pTarget), pHolder->Children[0]))
	{
		pTarget = this->Form.ParentOf(pTarget->Name.Text(), &uPlace);
		uPlace++;
	}
	else{
		uPlace = pTarget->Children.Count();
	}
	const CONTROLTYPE *pType = FormFile::TypeOf(*pTarget);
	if(!DesignParts::Accepts(pType, pHolder->Children[0]))
	{
		return false;
	}
	if(pType->uMaxParts && pTarget->Children.Count() + pHolder->Children.Count() > pType->uMaxParts)
	{
		this->Warn(String("There is no room for more ") + pType->sParts + ".");
		return true;
	}
	List<String> Taken = this->Form.Names();
	FormItem Last;
	for(uint uPart = 0; uPart < pHolder->Children.Count(); uPart++)
	{
		Last = pHolder->Children[uPart];
		this->NameCopies(&Last, &Taken);
		pTarget->Children.Insert(uPlace++, Last);
	}
	this->Commit();
	this->Select(Last.Name);
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The keys.

//A MainMenu or a ContextMenu is selected itself: down goes into it, and typing starts its next item.
bool FormDesigner::MenuKey(const FormItem *pMenu, const KEYPRESS *pKey)
{
	if(!pMenu || (!pMenu->Type.Is("MainMenu") && !pMenu->Type.Is("ContextMenu")) || (pKey->uModifiers & (KEYMOD_CTRL | KEYMOD_ALT)))
	{
		return false;
	}
	if(pKey->uKey == KEY_ARROWDOWN && pMenu->Children.Count())
	{
		this->Select(pMenu->Children[0].Name);
		return true;
	}
	DESIGNPART Place;
	char sTyped[UTF8_MAX_BYTES];
	const bool bTyped = pKey->uCharacter > ' ';
	const uint uTyped = bTyped ? Utf8Encode(pKey->uCharacter, sTyped) : 0;
	if((bTyped || pKey->uKey == KEY_ARROWDOWN) && this->Surface.Parts.FindNew(pMenu->Name, &Place))
	{
		this->StartEdit(Place, bTyped ? String(sTyped, uTyped) : String());
		if(bTyped)
		{
			this->PartBox.Select(uTyped, 0);
		}
		return true;
	}
	return false;
}

//False if the surface decides what it is for.
bool FormDesigner::PartKey(const KEYPRESS *pKey)
{
	const FormItem *pPart = this->SelectedPart();
	DESIGNPART Part;
	if(!pPart && this->Selection().Count() == 1)
	{
		return this->MenuKey(this->Form.Find(this->Selection()[0].Text()), pKey);
	}
	if(!pPart || !this->Surface.Parts.Find(pPart->Name, &Part))
	{
		return false;
	}
	const bool bDown = DesignParts::IsDown(Part);
	const uint uNext = bDown ? KEY_ARROWDOWN : KEY_ARROWRIGHT;
	const uint uBefore = bDown ? KEY_ARROWUP : KEY_ARROWLEFT;
	const uint uInto = bDown ? KEY_ARROWRIGHT : KEY_ARROWDOWN;
	const uint uOut = bDown ? KEY_ARROWLEFT : KEY_ARROWUP;
	const FormItem *pOwner = this->Form.Find(Part.Owner.Text());
	const uint uKey = pKey->uKey;
	if(pKey->uModifiers & KEYMOD_CTRL)
	{
		if(uKey == uNext || uKey == uBefore)
		{
			this->StepPart((uKey == uNext) ? 1 : -1);
			return true;
		}
		return false;
	}
	if(uKey == uNext || uKey == uBefore)
	{
		const int iNew = (int)Part.uIndex + ((uKey == uNext) ? 1 : -1);
		if(iNew >= 0 && iNew < (int)pOwner->Children.Count())
		{
			this->Select(pOwner->Children[iNew].Name);
		}
		else if(iNew < 0 && bDown)
		{
			this->Select(pOwner->Name);
		}
		else if(iNew > 0 && ControlTypes::FindProperty(FormFile::TypeOf(*pPart), "Text"))
		{
			this->EditNew(Part.Owner);
		}
		return true;
	}
	if(uKey == uInto && FormFile::TypeOf(*pPart)->sPart)
	{
		if(pPart->Children.Count())
		{
			this->Select(pPart->Children[0].Name);
		}
		else{
			this->EditNew(pPart->Name);
		}
		return true;
	}
	if(uKey == uInto || uKey == uOut || uKey == KEY_ESCAPE)
	{
		if(uKey != uInto)
		{
			this->Select(pOwner->Name);
		}
		return true;
	}
	if(uKey == KEY_F2)
	{
		this->EditPart();
		return true;
	}
	if(uKey == KEY_INSERT)
	{
		this->InsertPart(false);
		return true;
	}
	if(pKey->uCharacter > ' ' && ControlTypes::FindProperty(FormFile::TypeOf(*pPart), "Text"))
	{
		this->EditPart(pKey->uCharacter);
		return true;
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
