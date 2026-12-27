////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNPARTS_CPP_
#define _VISUALDEV_DESIGNPARTS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignParts, see DesignParts.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "FormDesigner.h"
#include "DesignSurface.h"
#include "DesignParts.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//As the menus of the Forms library.
#define ITEM_HEIGHT			22
#define SEPARATOR_HEIGHT	9
#define TEXT_LEFT			26
#define TEXT_RIGHT			20
#define SHORTCUT_GAP		24
#define MIN_MENU_WIDTH		120
#define SUBMENU_OVERLAP		3
#define CHECK_MARK			((char)251)

#define NEW_TEXT			"Type here"
#define NEW_PADDING			10			//At both sides of it.
#define PLUS_SIZE			22			//The place of a new one that has no text.
#define MENU_PLACE			8			//Of a ContextMenu, from the corner of the form.
#define EDGE_SIZE			3			//How close to the edge its width can be dragged.

static bool HasText(const CONTROLTYPE *pOwnerType)
{
	return strcmp(pOwnerType->sPart, "ToolBarButton") != 0 && strcmp(pOwnerType->sPart, "StatusBarPanel") != 0;
}

bool DesignParts::Accepts(const CONTROLTYPE *pOwner, const FormItem &Part)
{
	return pOwner->sPart && (Part.Type.Is(TYPE_SEPARATOR) ? pOwner->bSeparators : Part.Type.Is(pOwner->sPart));
}

bool DesignParts::IsOpen(const String &Name)
{
	for(uint uName = 0; uName < this->Chain.Count(); uName++)
	{
		if(this->Chain[uName].Is(Name.Text()))
		{
			return true;
		}
	}
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Where they are.

List<DESIGNPART> DesignParts::All(void)
{
	List<DESIGNPART> Found;
	FormFile *pFile = this->pOwner->File();
	this->Chain.Clear();
	if(this->pSurface->Selection().Count() == 1)
	{
		uint uIgnored = 0;
		String Name = this->pSurface->Selection()[0];
		while(!Name.IsEmpty())
		{
			this->Chain.Add(Name);
			const FormItem *pParent = pFile->ParentOf(Name.Text(), &uIgnored);
			Name = pParent ? pParent->Name : String();
		}
	}
	for(uint uItem = 0; uItem < this->pSurface->ItemCount(); uItem++)
	{
		const DESIGNITEM &Item = this->pSurface->Item(uItem);
		const FormItem *pItem = pFile->Find(Item.Name.Text());
		if(!Item.pType->sParts || !pItem)
		{
			continue;
		}
		const bool bOpen = this->IsOpen(Item.Name);
		if(Item.pControl)
		{
			//Those of a control that can be moved only once it is selected: the first drag is for the control.
			if(bOpen || Item.bDocked)
			{
				this->AddBar(*pItem, uItem, bOpen, &Found);
			}
		}
		else if(bOpen)
		{
			const Rect rForm = this->pSurface->ContentArea();
			this->AddMenu(*pItem, rForm.iX + MENU_PLACE, rForm.iY + MENU_PLACE, &Found);
		}
	}
	return Found;
}

void DesignParts::AddBar(const FormItem &Item, uint uItem, bool bOpen, List<DESIGNPART> *pOut)
{
	const CONTROLTYPE *pType = FormFile::TypeOf(Item);
	Control *pControl = this->pSurface->Item(uItem).pControl;
	const Rect rControl = this->pSurface->AreaOf(uItem);
	const uint uCount = Item.Children.Count();
	Rect rLast;
	Rect rFirst;
	int iOpen = -1;
	Rect rOpen;
	DESIGNPART Part;
	Part.Owner = Item.Name;
	Part.pOwnerType = pType;
	for(uint uPart = 0; uPart < uCount; uPart++)
	{
		Rect rArea = Item.Type.Is("MainMenu") ? ((MainMenu *)pControl)->MenuArea(uPart) : Item.Type.Is("ToolBar") ? ((ToolBar *)pControl)->PartArea(uPart)
			: Item.Type.Is("StatusBar") ? ((StatusBar *)pControl)->PanelArea(uPart) : Item.Type.Is("ListView") ? ((ListView *)pControl)->ColumnArea(uPart)
			: ((TreeList *)pControl)->ColumnArea(uPart);
		if(rArea.IsEmpty())
		{
			continue; //One too many.
		}
		rLast = rArea;
		rFirst = rFirst.IsEmpty() ? rArea : rFirst;
		Part.Name = Item.Children[uPart].Name;
		Part.uIndex = uPart;
		Part.rArea = rArea.Offset(rControl.iX, rControl.iY).Intersect(rControl);
		if(!Part.rArea.IsEmpty())
		{
			pOut->Add(Part);
		}
		if(Item.Type.Is("MainMenu") && this->IsOpen(Part.Name))
		{
			iOpen = (int)uPart;
			rOpen = Part.rArea;
		}
	}
	if((bOpen || !uCount) && (!pType->uMaxParts || uCount < pType->uMaxParts))
	{
		const int iTextWidth = Painter::TextWidth(NEW_TEXT) + 2 * NEW_PADDING;
		Rect rNew;
		if(Item.Type.Is("MainMenu"))
		{
			rNew = Rect(uCount ? rLast.Right() : 2, 0, iTextWidth, rControl.iHeight - 1);
		}
		else if(Item.Type.Is("ToolBar"))
		{
			rNew = Rect(uCount ? rLast.Right() + 2 : 3, (rControl.iHeight - PLUS_SIZE) / 2, PLUS_SIZE, PLUS_SIZE);
		}
		else if(Item.Type.Is("StatusBar"))
		{
			rNew = Rect((uCount ? rFirst.iX : rControl.iWidth - 4) - PLUS_SIZE - 2, 1, PLUS_SIZE, rControl.iHeight - 1);
		}
		else{
			//At the right of the last column, but never outside of the list.
			const int iMost = rControl.iWidth - 1 - PLUS_SIZE;
			rNew = uCount ? Rect((rLast.Right() < iMost) ? rLast.Right() : iMost, 1, PLUS_SIZE, PLUS_SIZE) : Rect(1, 1, iTextWidth, PLUS_SIZE);
		}
		Part.Name = String();
		Part.uIndex = Item.Type.Is("StatusBar") ? 0 : uCount; //The first panel is at the left.
		Part.rArea = rNew.Offset(rControl.iX, rControl.iY).Intersect(rControl);
		if(!Part.rArea.IsEmpty())
		{
			pOut->Add(Part);
		}
	}
	if(iOpen >= 0)
	{
		this->AddMenu(Item.Children[iOpen], rOpen.iX, rControl.Bottom(), pOut);
	}
}

void DesignParts::AddMenu(const FormItem &Owner, int iX, int iY, List<DESIGNPART> *pOut)
{
	int iWidth = MIN_MENU_WIDTH;
	int iHeight = 2 + ITEM_HEIGHT;
	for(uint uItem = 0; uItem < Owner.Children.Count(); uItem++)
	{
		const FormItem &Item = Owner.Children[uItem];
		const String Shortcut = Item.Value("Shortcut");
		const int iNeeds = TEXT_LEFT + Painter::MnemonicWidth(Item.Value("Text").Text()) + TEXT_RIGHT
			+ (Shortcut.IsEmpty() ? 0 : SHORTCUT_GAP + Painter::TextWidth(Shortcut.Text()));
		iWidth = (iNeeds > iWidth) ? iNeeds : iWidth;
		iHeight += Item.Type.Is(TYPE_SEPARATOR) ? SEPARATOR_HEIGHT : ITEM_HEIGHT;
	}
	DESIGNPART Part;
	Part.Owner = Owner.Name;
	Part.pOwnerType = FormFile::TypeOf(Owner);
	Part.rMenu = Rect(iX, iY, iWidth, iHeight);
	int iTop = iY + 1;
	int iOpen = -1;
	int iOpenTop = 0;
	for(uint uItem = 0; uItem <= Owner.Children.Count(); uItem++)
	{
		const bool bNew = uItem == Owner.Children.Count();
		const int iLine = (!bNew && Owner.Children[uItem].Type.Is(TYPE_SEPARATOR)) ? SEPARATOR_HEIGHT : ITEM_HEIGHT;
		Part.Name = bNew ? String() : Owner.Children[uItem].Name;
		Part.uIndex = uItem;
		Part.rArea = Rect(iX + 1, iTop, iWidth - 2, iLine);
		pOut->Add(Part);
		if(!bNew && iLine == ITEM_HEIGHT && this->IsOpen(Part.Name))
		{
			iOpen = (int)uItem;
			iOpenTop = iTop;
		}
		iTop += iLine;
	}
	if(iOpen >= 0)
	{
		this->AddMenu(Owner.Children[iOpen], iX + iWidth - SUBMENU_OVERLAP, iOpenTop - 1, pOut);
	}
}

bool DesignParts::At(int iX, int iY, DESIGNPART *pOut)
{
	const List<DESIGNPART> Parts = this->All();
	for(uint uPart = Parts.Count(); uPart > 0; uPart--)
	{
		if(Parts[uPart - 1].rArea.Contains(iX, iY))
		{
			*pOut = Parts[uPart - 1];
			return true;
		}
	}
	return false;
}

bool DesignParts::IsOnMenu(int iX, int iY)
{
	const List<DESIGNPART> Parts = this->All();
	for(uint uPart = 0; uPart < Parts.Count(); uPart++)
	{
		if(Parts[uPart].rMenu.Contains(iX, iY))
		{
			return true;
		}
	}
	return false;
}

bool DesignParts::FindNew(const String &Owner, DESIGNPART *pOut)
{
	const List<DESIGNPART> Parts = this->All();
	for(uint uPart = 0; uPart < Parts.Count(); uPart++)
	{
		if(Parts[uPart].Name.IsEmpty() && Parts[uPart].Owner.Is(Owner.Text()))
		{
			*pOut = Parts[uPart];
			return true;
		}
	}
	return false;
}

bool DesignParts::Find(const String &Name, DESIGNPART *pOut)
{
	const List<DESIGNPART> Parts = this->All();
	for(uint uPart = 0; uPart < Parts.Count() && !Name.IsEmpty(); uPart++)
	{
		if(Parts[uPart].Name.Is(Name.Text()))
		{
			*pOut = Parts[uPart];
			return true;
		}
	}
	return false;
}

Rect DesignParts::Bounds(void)
{
	const List<DESIGNPART> Parts = this->All();
	Rect rAll;
	for(uint uPart = 0; uPart < Parts.Count(); uPart++)
	{
		rAll = rAll.Union(Parts[uPart].rMenu);
	}
	return rAll;
}

bool DesignParts::IsOnEdge(const DESIGNPART &Part, int iX)
{
	const bool bPanel = Part.pOwnerType->sPart && strcmp(Part.pOwnerType->sPart, "StatusBarPanel") == 0;
	const bool bColumn = InStr("Column", Part.pOwnerType->sPart) >= 0;
	const int iEdge = bPanel ? Part.rArea.iX : Part.rArea.Right();
	return !Part.Name.IsEmpty() && (bPanel || bColumn) && iX >= iEdge - EDGE_SIZE && iX <= iEdge + EDGE_SIZE;
}

bool DesignParts::DropAt(const String &Name, int iX, int iY, String *pTarget, uint *pPlace, Rect *pLine)
{
	FormFile *pFile = this->pOwner->File();
	const FormItem *pDragged = pFile->Find(Name.Text());
	DESIGNPART Part;
	if(!pDragged || !this->At(iX, iY, &Part) || Part.Name.Is(Name.Text()))
	{
		return false;
	}
	const FormItem *pOver = pFile->Find(Part.Name.Text());
	if(Accepts(Part.pOwnerType, *pDragged))
	{
		const bool bDown = IsDown(Part);
		const bool bAfter = !Part.Name.IsEmpty() && (bDown ? iY >= Part.rArea.iY + Part.rArea.iHeight / 2 : iX >= Part.rArea.iX + Part.rArea.iWidth / 2);
		*pTarget = Part.Owner;
		*pPlace = Part.uIndex + (bAfter ? 1 : 0);
		*pLine = bDown ? Rect(Part.rArea.iX, bAfter ? Part.rArea.Bottom() - 1 : Part.rArea.iY - 1, Part.rArea.iWidth, 2)
			: Rect(bAfter ? Part.rArea.Right() - 1 : Part.rArea.iX - 1, Part.rArea.iY, 2, Part.rArea.iHeight);
	}
	else if(pOver && Accepts(FormFile::TypeOf(*pOver), *pDragged))
	{
		//An item on another menu of the bar: at the end of that one.
		*pTarget = Part.Name;
		*pPlace = pOver->Children.Count();
		*pLine = Rect(Part.rArea.iX, Part.rArea.Bottom() - 2, Part.rArea.iWidth, 2);
	}
	else{
		return false;
	}
	//Not in itself.
	uint uIgnored = 0;
	for(String Outer = *pTarget; !Outer.IsEmpty(); )
	{
		if(Outer.Is(Name.Text()))
		{
			return false;
		}
		const FormItem *pParent = pFile->ParentOf(Outer.Text(), &uIgnored);
		Outer = pParent ? pParent->Name : String();
	}
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Drawing.

void DesignParts::PaintLine(Painter *pPainter, const DESIGNPART &Part)
{
	const FormItem *pItem = this->pOwner->File()->Find(Part.Name.Text());
	const Rect &rLine = Part.rArea;
	const int iTextY = rLine.iY + (rLine.iHeight - Painter::LineHeight()) / 2;
	const int iTextX = rLine.iX - 1 + TEXT_LEFT;
	if(!pItem)
	{
		pPainter->DrawText(iTextX, iTextY, NEW_TEXT, COLOR_GRAY_TEXT);
		return;
	}
	if(this->IsOpen(Part.Name))
	{
		pPainter->FillRect(rLine.iX + 1, rLine.iY, rLine.iWidth - 2, rLine.iHeight, COLOR_MENU_HOT);
	}
	if(pItem->Type.Is(TYPE_SEPARATOR))
	{
		pPainter->FillRect(rLine.iX + 3, rLine.iY + SEPARATOR_HEIGHT / 2, rLine.iWidth - 6, 1, COLOR_BORDER);
		return;
	}
	const bool bEnabled = !pItem->Value("Enabled").Is("false");
	const uint uColor = bEnabled ? COLOR_TEXT : COLOR_GRAY_TEXT;
	const Image *pImage = this->pOwner->PictureOf(*pItem);
	if(pImage)
	{
		pPainter->DrawImage(Rect(rLine.iX + 4, rLine.iY + (ITEM_HEIGHT - ICON_SIZE) / 2, ICON_SIZE, ICON_SIZE), pImage, bEnabled ? 255 : 128);
	}
	else if(pItem->Value("Checked").Is("true"))
	{
		const char sCheck[2] = { CHECK_MARK, '\0' };
		pPainter->DrawText(rLine.iX + 8, iTextY, sCheck, uColor);
	}
	pPainter->DrawMnemonic(iTextX, iTextY, pItem->Value("Text").Text(), uColor);
	const String Shortcut = pItem->Value("Shortcut");
	const int iRight = rLine.Right() + 1;
	pPainter->DrawText(iRight - TEXT_RIGHT - Painter::TextWidth(Shortcut.Text()), iTextY, Shortcut.Text(), uColor);
	for(int iColumn = 0; iColumn < 4 && pItem->Children.Count(); iColumn++)
	{
		pPainter->FillRect(iRight - 12 + iColumn, rLine.iY + ITEM_HEIGHT / 2 - 3 + iColumn, 1, 7 - 2 * iColumn, uColor);
	}
}

void DesignParts::Paint(Painter *pPainter)
{
	const List<DESIGNPART> Parts = this->All();
	Rect rMenu;
	for(uint uPart = 0; uPart < Parts.Count(); uPart++)
	{
		const DESIGNPART &Part = Parts[uPart];
		const Rect &rArea = Part.rArea;
		if(IsDown(Part))
		{
			if(rMenu.iX != Part.rMenu.iX || rMenu.iY != Part.rMenu.iY)
			{
				rMenu = Part.rMenu;
				pPainter->FillRect(rMenu, COLOR_CONTENT);
				pPainter->DrawRect(rMenu, COLOR_BORDER);
			}
			this->PaintLine(pPainter, Part);
		}
		else if(!Part.Name.IsEmpty())
		{
			if(this->IsOpen(Part.Name))
			{
				pPainter->BlendRect(rArea, COLOR_SELECT, 40);
				pPainter->DrawRect(rArea, COLOR_SELECT);
			}
		}
		else if(HasText(Part.pOwnerType) && rArea.iWidth > PLUS_SIZE)
		{
			pPainter->FillRect(rArea, COLOR_CONTENT);
			pPainter->DrawFocusRect(rArea.iX, rArea.iY, rArea.iWidth, rArea.iHeight, COLOR_GRAY_TEXT);
			pPainter->DrawText(rArea.iX + NEW_PADDING, rArea.iY + (rArea.iHeight - Painter::LineHeight()) / 2, NEW_TEXT, COLOR_GRAY_TEXT);
		}
		else{
			const int iX = rArea.iX + rArea.iWidth / 2;
			const int iY = rArea.iY + rArea.iHeight / 2;
			pPainter->FillRect(rArea, COLOR_CONTENT);
			pPainter->DrawFocusRect(rArea.iX, rArea.iY, rArea.iWidth, rArea.iHeight, COLOR_GRAY_TEXT);
			pPainter->FillRect(iX - 4, iY, 9, 1, COLOR_TEXT);
			pPainter->FillRect(iX, iY - 4, 1, 9, COLOR_TEXT);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
