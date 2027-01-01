////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNSURFACE_CPP_
#define _VISUALDEV_DESIGNSURFACE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignSurface, see DesignSurface.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "DesignControls.h"
#include "FormDesigner.h"
#include "DesignSurface.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define FORM_MARGIN			16			//Around the form.
#define FRAME_SIZE			1
#define TITLE_SPACE			(FORM_TITLE_HEIGHT + FRAME_SIZE)
#define HANDLE_SIZE			7
#define DRAG_START			4			//How far the mouse has to go before something is dragged.
#define SNAP_DISTANCE		4			//How close to the edge of another control it jumps there.
#define MIN_SIZE			4
#define GRAB_SIZE			8			//The smallest that the mouse finds, see GrabAreaOf().
#define TRAY_WIDTH			120			//Of a control that can not be seen, below the form.
#define TRAY_HEIGHT			24
#define TRAY_GAP			8
#define NO_TARGET			(-2)
#define MIN_PART_WIDTH		16			//Of a column or panel.

static int Max(int iFirst, int iSecond)
{
	return (iFirst > iSecond) ? iFirst : iSecond;
}

static int Min(int iFirst, int iSecond)
{
	return (iFirst < iSecond) ? iFirst : iSecond;
}

//To the closest dot, also for a negative number.
static int OnGrid(int iValue)
{
	const int iUp = iValue + DESIGN_GRID / 2;
	return iUp - ((iUp % DESIGN_GRID + DESIGN_GRID) % DESIGN_GRID);
}

static Rect Between(int iX1, int iY1, int iX2, int iY2)
{
	return Rect(Min(iX1, iX2), Min(iY1, iY2), Max(iX1, iX2) - Min(iX1, iX2), Max(iY1, iY2) - Min(iY1, iY2));
}

static bool IsSame(const Rect &rFirst, const Rect &rSecond)
{
	return rFirst.iX == rSecond.iX && rFirst.iY == rSecond.iY && rFirst.iWidth == rSecond.iWidth && rFirst.iHeight == rSecond.iHeight;
}

static String PairOf(int iFirst, int iSecond)
{
	char sPair[32];
	snprintf(sPair, sizeof(sPair), "%d, %d", iFirst, iSecond);
	return String(sPair);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void DesignCanvas::OnPaint(Painter *pPainter)
{
	Control::OnPaint(pPainter);
	for(int iY = DESIGN_GRID; iY < this->iHeight && this->bGrid; iY += DESIGN_GRID)
	{
		for(int iX = DESIGN_GRID; iX < this->iWidth; iX += DESIGN_GRID)
		{
			pPainter->BlendPixel(iX, iY, COLOR_TEXT, 90);
		}
	}
}

void DesignOverlay::OnPaint(Painter *pPainter)
{
	this->pSurface->PaintOver(pPainter);
}

DesignSurface::DesignSurface(FormDesigner *pOwner) : Parts(this, pOwner)
{
	this->pOwner = pOwner;
	this->bOrdering = false;
	this->iScrollX = 0;
	this->iScrollY = 0;
	this->eAction = DESIGN_NONE;
	this->iPressX = 0;
	this->iPressY = 0;
	this->iHandle = -1;
	this->iTarget = NO_TARGET;
	this->SetPreview(true);
	this->SetTabStop(true);
	this->SetBackColor(COLOR_SCROLL);
	this->SetAllowDrop(true);
	this->DragOver.Add(this, &DesignSurface::OnDragged);
	this->DragDrop.Add(this, &DesignSurface::OnDropped);
	this->Canvas.SetBackColor(COLOR_FACE);
	this->Add(&this->Canvas);
	this->Overlay.pSurface = this;
	this->Add(&this->Overlay);
}

DesignSurface::~DesignSurface(void)
{
	this->Clear();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The controls.

void DesignSurface::Clear(void)
{
	//Backwards: what is on a Panel before the Panel.
	for(uint uItem = this->Items.Count(); uItem > 0; uItem--)
	{
		delete this->Items[uItem - 1].pControl;
	}
	this->Items.Clear();
}

void DesignSurface::AddItems(const FormItem &Parent, Control *pParent, int iParent, const String &Before)
{
	uint uNumber = 0;
	for(uint uChild = 0; uChild < Parent.Children.Count(); uChild++)
	{
		const FormItem &Child = Parent.Children[uChild];
		char sNumber[16];
		DESIGNITEM Item;
		Item.Name = Child.Name;
		Item.pType = FormFile::TypeOf(Child);
		Item.bDocked = FormFile::IsDocked(Child);
		if(FormDesigner::IsOrdered(Item.pType))
		{
			snprintf(sNumber, sizeof(sNumber), "%u", ++uNumber);
			Item.Number = Before + sNumber;
		}
		Item.iParent = iParent;
		Item.pControl = DesignControls::Create(Child);
		if(Item.pControl)
		{
			if(Item.pControl->Width() == 0 && Item.pControl->Height() == 0 && !Child.Find("Size"))
			{
				Item.pControl->SetSize(this->pOwner->SizeOf(Child).iWidth, this->pOwner->SizeOf(Child).iHeight);
			}
			const List<const PROPERTYTYPE *> Properties = ControlTypes::Properties(Item.pType);
			for(uint uProperty = 0; uProperty < Properties.Count(); uProperty++)
			{
				const String Value = Child.Value(Properties[uProperty]->sName);
				const PROPERTYKIND eKind = Properties[uProperty]->eKind;
				Image *pImage = (eKind == PROPERTY_IMAGE) ? this->pOwner->FindImage(Value) : (eKind == PROPERTY_ICON) ? this->pOwner->FindIcon(Value) : NULL;
				DesignControls::Set(Item.pControl, Child, Properties[uProperty], Value, pImage);
			}
			if(Item.pType->sParts)
			{
				List<const Image *> Images;
				for(uint uPart = 0; uPart < Child.Children.Count(); uPart++)
				{
					Images.Add(this->pOwner->PictureOf(Child.Children[uPart]));
				}
				DesignControls::AddParts(Item.pControl, Child, Images);
			}
			Item.rBuilt = Item.pControl->Bounds();
			pParent->Add(Item.pControl);
		}
		this->Items.Add(Item);
		if(!Item.pType->sParts)
		{
			this->AddItems(Child, Item.pControl, (int)this->Items.Count() - 1, Item.Number + ".");
		}
	}
}

//The main menu at the top, the tool bars below it, and the status bar at the bottom. On a Panel, only a tool bar.
void DesignSurface::Dock(void)
{
	for(int iParent = -1; iParent < (int)this->Items.Count(); iParent++)
	{
		Control *pParent = (iParent >= 0) ? this->Items[iParent].pControl : (Control *)&this->Canvas;
		int iTop = 0;
		for(uint uPlace = 0; uPlace < 2 * this->Items.Count(); uPlace++)
		{
			const DESIGNITEM &Item = this->Items[uPlace % this->Items.Count()];
			const bool bTool = Item.pControl && Item.pType->sParts && strcmp(Item.pType->sName, "ToolBar") == 0;
			if(!Item.bDocked || Item.iParent != iParent || bTool != (uPlace >= this->Items.Count()))
			{
				continue;
			}
			const int iHeight = Item.pControl->Height();
			const bool bBottom = strcmp(Item.pType->sName, "StatusBar") == 0;
			Item.pControl->SetBounds(0, bBottom ? pParent->ClientHeight() - iHeight : iTop, pParent->ClientWidth(), iHeight);
			Item.pControl->SetAnchor(ANCHOR_LEFT | ANCHOR_RIGHT | (bBottom ? ANCHOR_BOTTOM : ANCHOR_TOP));
			const bool bHidden = !bTool && this->pOwner->File()->Find(Item.Name.Text())->Value("Visible").Is("false");
			iTop += (bBottom || bHidden) ? 0 : iHeight;
		}
	}
}

Rect DesignSurface::ContentArea(void)
{
	Rect rArea = this->Canvas.Bounds();
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		if(this->Items[uItem].bDocked && this->Items[uItem].iParent < 0)
		{
			const Rect rBar = this->AreaOf(uItem);
			if(strcmp(this->Items[uItem].pType->sName, "StatusBar") == 0)
			{
				rArea.iHeight = rBar.iY - rArea.iY;
			}
			else if(rBar.Bottom() > rArea.iY)
			{
				rArea.iHeight -= rBar.Bottom() - rArea.iY;
				rArea.iY = rBar.Bottom();
			}
		}
	}
	return rArea;
}

void DesignSurface::Build(void)
{
	const FormItem &Form = this->pOwner->File()->Form;
	this->Clear();
	this->eAction = DESIGN_NONE;
	this->iTarget = NO_TARGET;
	this->Guides[0] = this->Guides[1] = Rect();
	const String Color = Form.Value("BackColor");
	this->Canvas.SetBackColor(Color.IsEmpty() ? COLOR_FACE : DesignControls::ColorOf(Color));
	const String Fore = Form.Value("ForeColor");
	this->Canvas.SetForeColor(Fore.IsEmpty() ? COLOR_TEXT : DesignControls::ColorOf(Fore));
	const Rect rSize = this->pOwner->SizeOf(Form);
	this->Canvas.SetSize(rSize.iWidth, rSize.iHeight);
	this->AddItems(Form, &this->Canvas, -1, String());
	this->Dock();

	List<String> Still;
	for(uint uName = 0; uName < this->Selected.Count(); uName++)
	{
		if(this->pOwner->File()->Find(this->Selected[uName].Text()))
		{
			Still.Add(this->Selected[uName]);
		}
	}
	for(uint uName = 0; uName < this->Outer.Count() && !Still.Count(); uName++)
	{
		//A part is gone, by an undo: its menu stays open.
		if(this->pOwner->File()->Find(this->Outer[uName].Text()))
		{
			Still.Add(this->Outer[uName]);
		}
	}
	this->Selected = Still;
	this->Layout();
}

void DesignSurface::OnFontChanged(void)
{
	Control::OnFontChanged();
	this->Build(); //A label has another size, which is not one that the user has given it.
}

int DesignSurface::TitleHeight(void)
{
	return this->pOwner->File()->Form.Value("BorderStyle").Is("None") ? 0 : TITLE_SPACE;
}

Rect DesignSurface::FormArea(void)
{
	return Rect(FORM_MARGIN - this->iScrollX, FORM_MARGIN - this->iScrollY, this->Canvas.Width() + 2 * FRAME_SIZE,
		this->Canvas.Height() + 2 * FRAME_SIZE + this->TitleHeight());
}

int DesignSurface::ContentWidth(void)
{
	int iWidth = this->Canvas.Width() + 2 * FRAME_SIZE;
	int iTray = 0;
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		iTray += this->Items[uItem].pControl ? 0 : TRAY_WIDTH + TRAY_GAP;
	}
	iWidth = Max(iWidth, iTray);
	return Max(iWidth, this->Parts.Bounds().Right() + this->iScrollX - FORM_MARGIN) + 2 * FORM_MARGIN;
}

int DesignSurface::ContentHeight(void)
{
	bool bTray = false;
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		bTray = bTray || !this->Items[uItem].pControl;
	}
	const int iHeight = this->Canvas.Height() + 2 * FRAME_SIZE + this->TitleHeight() + (bTray ? TRAY_HEIGHT + FORM_MARGIN : 0);
	return Max(iHeight, this->Parts.Bounds().Bottom() + this->iScrollY - FORM_MARGIN) + 2 * FORM_MARGIN;
}

Rect DesignSurface::SelectedArea(void)
{
	const String Name = this->Selected.Count() ? this->Selected[this->Selected.Count() - 1] : String();
	const int iItem = this->IndexOf(Name);
	DESIGNPART Part;
	return (iItem >= 0) ? this->AreaOf(iItem) : this->Parts.Find(Name, &Part) ? Part.rArea : Rect();
}

void DesignSurface::SetScroll(int iX, int iY)
{
	this->iScrollX = iX;
	this->iScrollY = iY;
	this->Layout();
}

void DesignSurface::Layout(void)
{
	const Rect rForm = this->FormArea();
	this->Canvas.SetLocation(rForm.iX + FRAME_SIZE, rForm.iY + FRAME_SIZE + this->TitleHeight());
	this->Overlay.SetBounds(0, 0, this->iWidth, this->iHeight);
	this->Invalidate();
}

void DesignSurface::OnResize(void)
{
	Control::OnResize();
	this->Layout();
}

int DesignSurface::IndexOf(const String &Name)
{
	for(uint uItem = 0; uItem < this->Items.Count() && !Name.IsEmpty(); uItem++)
	{
		if(this->Items[uItem].Name.Is(Name.Text()))
		{
			return (int)uItem;
		}
	}
	return -1;
}

Rect DesignSurface::GrabAreaOf(uint uItem)
{
	Rect rArea = this->AreaOf(uItem);
	rArea.iWidth = Max(rArea.iWidth, GRAB_SIZE);
	rArea.iHeight = Max(rArea.iHeight, GRAB_SIZE);
	return rArea;
}

Rect DesignSurface::AreaOf(uint uItem)
{
	Control *pControl = this->Items[uItem].pControl;
	if(pControl)
	{
		return Rect(pControl->FormX() - this->FormX(), pControl->FormY() - this->FormY(), pControl->Width(), pControl->Height());
	}
	const Rect rForm = this->FormArea();
	int iX = rForm.iX;
	for(uint uOther = 0; uOther < uItem; uOther++)
	{
		iX += this->Items[uOther].pControl ? 0 : TRAY_WIDTH + TRAY_GAP;
	}
	return Rect(iX, rForm.Bottom() + FORM_MARGIN, TRAY_WIDTH, TRAY_HEIGHT);
}

Rect DesignSurface::Area(const String &Name)
{
	const int iItem = this->IndexOf(Name);
	return (iItem >= 0) ? this->AreaOf(iItem) : this->Canvas.Bounds();
}

Rect DesignSurface::Bounds(const String &Name)
{
	const int iItem = this->IndexOf(Name);
	if(iItem < 0)
	{
		return Rect(0, 0, this->Canvas.Width(), this->Canvas.Height());
	}
	return this->Items[iItem].pControl ? this->Items[iItem].pControl->Bounds() : Rect();
}

void DesignSurface::SetItemBounds(uint uItem, const Rect &rNew)
{
	if(this->Items[uItem].pControl && !this->Items[uItem].bDocked)
	{
		this->Items[uItem].pControl->SetBounds(rNew.iX, rNew.iY, Max(rNew.iWidth, MIN_SIZE), Max(rNew.iHeight, MIN_SIZE));
	}
}

bool DesignSurface::Store(void)
{
	FormFile *pFile = this->pOwner->File();
	bool bStored = false;
	const Rect rForm = this->pOwner->SizeOf(pFile->Form);
	if(rForm.iWidth != this->Canvas.Width() || rForm.iHeight != this->Canvas.Height())
	{
		pFile->Form.Set("ClientSize", PairOf(this->Canvas.Width(), this->Canvas.Height()));
		bStored = true;
	}
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		const DESIGNITEM &Item = this->Items[uItem];
		FormItem *pItem = pFile->Find(Item.Name.Text());
		if(!Item.pControl || !pItem || Item.bDocked)
		{
			continue;
		}
		const Rect rNow = Item.pControl->Bounds();
		if(rNow.iX != Item.rBuilt.iX || rNow.iY != Item.rBuilt.iY)
		{
			pItem->Set("Location", PairOf(rNow.iX, rNow.iY));
			bStored = true;
		}
		if(rNow.iWidth != Item.rBuilt.iWidth || rNow.iHeight != Item.rBuilt.iHeight)
		{
			if(ControlTypes::FindProperty(Item.pType, "AutoSize") && rNow.iWidth != Item.rBuilt.iWidth)
			{
				pItem->Set("AutoSize", "false"); //Otherwise it goes back to the width of its text.
			}
			pItem->Set("Size", PairOf(rNow.iWidth, rNow.iHeight));
			bStored = true;
		}
	}
	return bStored;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The selection.

bool DesignSurface::IsSelected(const String &Name) const
{
	for(uint uName = 0; uName < this->Selected.Count(); uName++)
	{
		if(this->Selected[uName].Is(Name.Text()))
		{
			return true;
		}
	}
	return false;
}

void DesignSurface::Select(const String &Name, bool bAdd)
{
	List<String> New;
	const bool bWas = this->IsSelected(Name);
	for(uint uName = 0; uName < this->Selected.Count() && bAdd; uName++)
	{
		if(!this->Selected[uName].Is(Name.Text()))
		{
			New.Add(this->Selected[uName]);
		}
	}
	if(!Name.IsEmpty() && !(bAdd && bWas))
	{
		New.Add(Name);
	}
	this->SetSelection(New);
}

void DesignSurface::SetSelection(const List<String> &Names)
{
	//A part is alone: the last one decides whether it is one, or some controls.
	List<String> New;
	const bool bPart = Names.Count() && this->IndexOf(Names[Names.Count() - 1]) < 0;
	for(uint uName = bPart ? Names.Count() - 1 : 0; uName < Names.Count(); uName++)
	{
		if(bPart || this->IndexOf(Names[uName]) >= 0)
		{
			New.Add(Names[uName]);
		}
	}
	this->Selected = New;
	this->Outer.Clear();
	for(String Name = bPart ? New[0] : String(); !Name.IsEmpty(); )
	{
		uint uIgnored = 0;
		const FormItem *pParent = this->pOwner->File()->ParentOf(Name.Text(), &uIgnored);
		Name = pParent ? pParent->Name : String();
		if(!Name.IsEmpty())
		{
			this->Outer.Add(Name);
		}
	}
	this->Invalidate();
	this->pOwner->OnSelection();
}

void DesignSurface::SelectAll(void)
{
	const int iMain = this->Selected.Count() ? this->IndexOf(this->Selected[this->Selected.Count() - 1]) : -1;
	const int iParent = (iMain >= 0) ? this->Items[iMain].iParent : -1;
	List<String> All;
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		if(this->Items[uItem].iParent == iParent)
		{
			All.Add(this->Items[uItem].Name);
		}
	}
	this->SetSelection(All);
}

bool DesignSurface::IsUnderSelection(int iItem)
{
	for(; iItem >= 0; iItem = this->Items[iItem].iParent)
	{
		if(this->IsSelected(this->Items[iItem].Name))
		{
			return true;
		}
	}
	return false;
}

List<String> DesignSurface::Outermost(void)
{
	List<String> Names;
	for(uint uName = 0; uName < this->Selected.Count(); uName++)
	{
		const int iItem = this->IndexOf(this->Selected[uName]);
		if(iItem >= 0 && !this->IsUnderSelection(this->Items[iItem].iParent))
		{
			Names.Add(this->Selected[uName]);
		}
	}
	return Names;
}

void DesignSurface::SelectNext(int iStep)
{
	const int iCount = (int)this->Items.Count();
	if(iCount)
	{
		int iNow = this->Selected.Count() ? this->IndexOf(this->Selected[this->Selected.Count() - 1]) : (iStep > 0) ? -1 : iCount;
		if(this->Selected.Count() && iNow < 0)
		{
			//From a part: the control that it is in.
			uint uIgnored = 0;
			for(String Name = this->Selected[0]; iNow < 0; iNow = this->IndexOf(Name))
			{
				Name = this->pOwner->File()->ParentOf(Name.Text(), &uIgnored)->Name;
			}
		}
		this->Select(this->Items[(iNow + iStep + iCount) % iCount].Name);
		this->pOwner->ScrollToSelected();
	}
}

int DesignSurface::ItemAt(int iX, int iY, bool bContainer, bool bNotSelected)
{
	for(int iItem = (int)this->Items.Count() - 1; iItem >= 0; iItem--)
	{
		//What is outside of its Panel can not be seen.
		bool bInside = (!bContainer || this->Items[iItem].pType->bContainer) && !(bNotSelected && this->IsUnderSelection(iItem));
		for(int iOuter = iItem; iOuter >= 0 && bInside; iOuter = this->Items[iOuter].iParent)
		{
			bInside = this->GrabAreaOf(iOuter).Contains(iX, iY);
		}
		if(bInside && (!this->Items[iItem].pControl || this->Canvas.Bounds().Contains(iX, iY)))
		{
			return iItem;
		}
	}
	return -1;
}

String DesignSurface::ContainerAt(int iX, int iY)
{
	const int iItem = this->ItemAt(iX, iY, true);
	return (iItem >= 0) ? this->Items[iItem].Name : String();
}

void DesignSurface::PlaceIn(const String &Container, int *pX, int *pY)
{
	const int iItem = this->IndexOf(Container);
	Control *pParent = (iItem >= 0) ? this->Items[iItem].pControl : (Control *)&this->Canvas;
	*pX -= pParent->FormX() - this->FormX() + pParent->ClientRect().iX;
	*pY -= pParent->FormY() - this->FormY() + pParent->ClientRect().iY;
	*pX = this->Canvas.bGrid ? OnGrid(*pX) : *pX;
	*pY = this->Canvas.bGrid ? OnGrid(*pY) : *pY;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The handles.

bool DesignSurface::CanSize(void)
{
	const int iItem = (this->Selected.Count() == 1) ? this->IndexOf(this->Selected[0]) : -1;
	return !this->bOrdering && (!this->Selected.Count() || (iItem >= 0 && this->Items[iItem].pControl && !this->Items[iItem].bDocked));
}

Rect DesignSurface::HandleArea(int iHandle)
{
	static const int gSides[8][2] = { { 0, 0 }, { 1, 0 }, { 2, 0 }, { 2, 1 }, { 2, 2 }, { 1, 2 }, { 0, 2 }, { 0, 1 } };
	Rect rArea = this->Selected.Count() ? this->Area(this->Selected[this->Selected.Count() - 1]) : this->FormArea();
	rArea = Rect(rArea.iX - HANDLE_SIZE, rArea.iY - HANDLE_SIZE, rArea.iWidth + HANDLE_SIZE, rArea.iHeight + HANDLE_SIZE);
	return Rect(rArea.iX + gSides[iHandle][0] * rArea.iWidth / 2, rArea.iY + gSides[iHandle][1] * rArea.iHeight / 2, HANDLE_SIZE, HANDLE_SIZE);
}

int DesignSurface::HandleAt(int iX, int iY)
{
	for(int iHandle = 0; iHandle < 8 && this->CanSize(); iHandle++)
	{
		//The form grows to the right and down only.
		const bool bHas = this->Selected.Count() || (iHandle >= 3 && iHandle <= 5);
		const Rect rHandle = this->HandleArea(iHandle);
		if(bHas && Rect(rHandle.iX - 1, rHandle.iY - 1, HANDLE_SIZE + 2, HANDLE_SIZE + 2).Contains(iX, iY))
		{
			return iHandle;
		}
	}
	return -1;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Dragging.

//iEdge is a place of what is dragged, in its parent: a vertical edge has an X. iOther is the place of its other direction, for the line.
int DesignSurface::SnapEdge(int iEdge, int iOther, bool bVertical, bool bFree, Rect *pGuide)
{
	if(bFree)
	{
		return iEdge;
	}
	const int iMain = this->Selected.Count() ? this->IndexOf(this->Selected[this->Selected.Count() - 1]) : -1;
	const int iParent = (iMain >= 0) ? this->Items[iMain].iParent : -1;
	int iBest = SNAP_DISTANCE + 1;
	int iPlace = iEdge;
	for(uint uItem = 0; uItem < this->Items.Count() && iMain >= 0; uItem++)
	{
		const DESIGNITEM &Item = this->Items[uItem];
		if(Item.iParent != iParent || !Item.pControl || this->IsUnderSelection(uItem))
		{
			continue;
		}
		const Rect rOther = Item.pControl->Bounds();
		const int iEdges[2] = { bVertical ? rOther.iX : rOther.iY, bVertical ? rOther.Right() : rOther.Bottom() };
		for(int iSide = 0; iSide < 2; iSide++)
		{
			const int iAway = (iEdges[iSide] > iEdge) ? iEdges[iSide] - iEdge : iEdge - iEdges[iSide];
			if(iAway < iBest)
			{
				iBest = iAway;
				iPlace = iEdges[iSide];
				//From the one to the other, on the surface.
				const Rect rArea = this->AreaOf(uItem);
				const int iFrom = bVertical ? iOther + rArea.iY - rOther.iY : iOther + rArea.iX - rOther.iX;
				const int iLine = iPlace + (bVertical ? rArea.iX - rOther.iX : rArea.iY - rOther.iY);
				const int iStart = Min(iFrom, bVertical ? rArea.iY : rArea.iX);
				const int iEnd = Max(iFrom, bVertical ? rArea.Bottom() : rArea.Right());
				*pGuide = bVertical ? Rect(iLine, iStart, 1, iEnd - iStart) : Rect(iStart, iLine, iEnd - iStart, 1);
			}
		}
	}
	return (iBest <= SNAP_DISTANCE) ? iPlace : this->Canvas.bGrid ? OnGrid(iEdge) : iEdge;
}

void DesignSurface::BeginMove(void)
{
	const List<String> Names = this->Outermost();
	this->Starts.Clear();
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		this->Starts.Add(this->Bounds(Names[uName]));
	}
	this->eAction = DESIGN_MOVE;
}

void DesignSurface::MoveTo(int iDeltaX, int iDeltaY, bool bFree)
{
	const List<String> Names = this->Outermost();
	this->Guides[0] = this->Guides[1] = Rect();
	if(!Names.Count())
	{
		return;
	}
	//The main one decides, by the edge that is closer to something. The others stay where they are next to it.
	const Rect rMain = this->Starts[Names.Count() - 1];
	const int iX = rMain.iX + iDeltaX;
	const int iY = rMain.iY + iDeltaY;
	int iNewX = this->SnapEdge(iX, iY, true, bFree, &this->Guides[0]);
	int iNewY = this->SnapEdge(iY, iX, false, bFree, &this->Guides[1]);
	Rect rGuide;
	if(this->Guides[0].IsEmpty())
	{
		const int iRight = this->SnapEdge(iX + rMain.iWidth, iY, true, bFree, &rGuide) - rMain.iWidth;
		iNewX = rGuide.IsEmpty() ? iNewX : iRight;
		this->Guides[0] = rGuide;
	}
	if(this->Guides[1].IsEmpty())
	{
		rGuide = Rect();
		const int iBottom = this->SnapEdge(iY + rMain.iHeight, iX, false, bFree, &rGuide) - rMain.iHeight;
		iNewY = rGuide.IsEmpty() ? iNewY : iBottom;
		this->Guides[1] = rGuide;
	}
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		const Rect &rOld = this->Starts[uName];
		this->SetItemBounds(this->IndexOf(Names[uName]), Rect(rOld.iX + iNewX - rMain.iX, rOld.iY + iNewY - rMain.iY, rOld.iWidth, rOld.iHeight));
	}
	this->Invalidate();
}

void DesignSurface::SizeTo(int iDeltaX, int iDeltaY, bool bFree)
{
	const bool bLeft = this->iHandle == 0 || this->iHandle >= 6;
	const bool bRight = this->iHandle >= 2 && this->iHandle <= 4;
	const bool bTop = this->iHandle <= 2;
	const bool bBottom = this->iHandle >= 4 && this->iHandle <= 6;
	int iLeft = this->rStart.iX;
	int iTop = this->rStart.iY;
	int iRight = this->rStart.Right();
	int iBottom = this->rStart.Bottom();
	this->Guides[0] = this->Guides[1] = Rect();
	iLeft = bLeft ? Min(this->SnapEdge(iLeft + iDeltaX, iTop, true, bFree, &this->Guides[0]), iRight - MIN_SIZE) : iLeft;
	iRight = bRight ? Max(this->SnapEdge(iRight + iDeltaX, iTop, true, bFree, &this->Guides[0]), iLeft + MIN_SIZE) : iRight;
	iTop = bTop ? Min(this->SnapEdge(iTop + iDeltaY, iLeft, false, bFree, &this->Guides[1]), iBottom - MIN_SIZE) : iTop;
	iBottom = bBottom ? Max(this->SnapEdge(iBottom + iDeltaY, iLeft, false, bFree, &this->Guides[1]), iTop + MIN_SIZE) : iBottom;
	if(this->Selected.Count())
	{
		this->SetItemBounds(this->IndexOf(this->Selected[0]), Rect(iLeft, iTop, iRight - iLeft, iBottom - iTop));
	}
	else{
		this->Canvas.SetSize(iRight, iBottom);
	}
	this->Invalidate();
}

void DesignSurface::EndMove(void)
{
	const List<String> Names = this->Outermost();
	List<Rect> Areas;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		Areas.Add(this->Area(Names[uName]));
	}
	(void)this->Store();
	if(this->iTarget != NO_TARGET)
	{
		//What it is on now. The place stays the same on the surface.
		const int iContainer = this->iTarget;
		const String Target = (iContainer >= 0) ? this->Items[iContainer].Name : String();
		Control *pParent = (iContainer >= 0) ? this->Items[iContainer].pControl : (Control *)&this->Canvas;
		const int iLeft = pParent->FormX() - this->FormX() + pParent->ClientRect().iX;
		const int iTop = pParent->FormY() - this->FormY() + pParent->ClientRect().iY;
		for(uint uName = 0; uName < Names.Count(); uName++)
		{
			const int iItem = this->IndexOf(Names[uName]);
			if(this->Items[iItem].pControl && this->Items[iItem].iParent != iContainer && !this->Items[iItem].bDocked)
			{
				this->pOwner->MoveInto(Names[uName], Target, PairOf(Areas[uName].iX - iLeft, Areas[uName].iY - iTop));
			}
		}
	}
	this->pOwner->Commit();
}

void DesignSurface::EndBox(bool bAdd)
{
	List<String> New;
	if(bAdd)
	{
		New = this->Selected;
	}
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		//Not a Panel that it was started on: it is around the box.
		const Rect rItem = this->GrabAreaOf(uItem);
		const Rect rBoth = rItem.Intersect(this->rBox);
		if(!rBoth.IsEmpty() && !(this->Items[uItem].pType->bContainer && IsSame(rBoth, this->rBox)) && !(bAdd && this->IsSelected(this->Items[uItem].Name)))
		{
			New.Add(this->Items[uItem].Name);
		}
	}
	this->SetSelection(New);
}

//A column or a panel has an edge for its width. Everything else of it can be dragged to another place.
void DesignSurface::PressPart(const DESIGNPART &Part, int iX)
{
	this->Pressed = Part;
	if(Part.Name.IsEmpty())
	{
		this->eAction = DESIGN_NONE;
		this->pOwner->NewPart(Part);
		return;
	}
	if(!this->IsSelected(Part.Name))
	{
		this->Select(Part.Name);
	}
	this->eAction = this->Parts.IsOnEdge(Part, iX) ? DESIGN_EDGE : DESIGN_PART;
}

//Displays what a drop would do.
void DesignSurface::DragPart(int iX, int iY)
{
	String Target;
	uint uPlace = 0;
	this->Guides[0] = this->Guides[1] = Rect();
	if(this->eAction == DESIGN_EDGE)
	{
		this->Guides[0] = Rect(iX, this->Pressed.rArea.iY, 1, this->Pressed.rArea.iHeight);
	}
	else if(!this->Parts.DropAt(this->Pressed.Name, iX, iY, &Target, &uPlace, &this->Guides[0]))
	{
		this->Guides[0] = Rect();
	}
	this->Invalidate();
}

void DesignSurface::EndPart(int iX, int iY)
{
	const int iDelta = iX - this->iPressX;
	if(iDelta * iDelta + (iY - this->iPressY) * (iY - this->iPressY) < DRAG_START * DRAG_START)
	{
		return;
	}
	String Target;
	uint uPlace = 0;
	Rect rIgnored;
	if(this->Parts.DropAt(this->Pressed.Name, iX, iY, &Target, &uPlace, &rIgnored))
	{
		this->pOwner->MovePart(this->Pressed.Name, Target, uPlace);
	}
}

void DesignSurface::Cancel(void)
{
	const bool bDragged = this->eAction == DESIGN_MOVE || this->eAction == DESIGN_SIZE;
	this->eAction = DESIGN_NONE;
	if(bDragged)
	{
		this->Build();
	}
	this->Invalidate();
}

void DesignSurface::OnMouseDown(const MOUSEEVENT *pMouse)
{
	const bool bLeft = (pMouse->uChanged & MOUSEBUTTON_LEFT) != 0;
	const bool bAdd = (pMouse->uModifiers & (KEYMOD_CTRL | KEYMOD_SHIFT)) != 0;
	const int iItem = this->ItemAt(pMouse->iX, pMouse->iY);
	const String Name = (iItem >= 0) ? this->Items[iItem].Name : String();
	if(this->eAction != DESIGN_NONE)
	{
		this->Cancel(); //The other button.
		return;
	}
	this->iPressX = pMouse->iX;
	this->iPressY = pMouse->iY;
	this->iTarget = NO_TARGET;
	this->rBox = Rect(pMouse->iX, pMouse->iY, 0, 0);
	DESIGNPART Part;
	if(!this->bOrdering && this->sTool.IsEmpty() && this->Parts.At(pMouse->iX, pMouse->iY, &Part))
	{
		if(bLeft)
		{
			this->PressPart(Part, pMouse->iX);
		}
		else if(!Part.Name.IsEmpty())
		{
			this->Select(Part.Name);
		}
		return;
	}
	if(!this->bOrdering && this->sTool.IsEmpty() && this->Parts.IsOnMenu(pMouse->iX, pMouse->iY))
	{
		return;
	}
	if(!bLeft)
	{
		if((pMouse->uChanged & MOUSEBUTTON_RIGHT) && !this->IsSelected(Name))
		{
			this->Select(Name);
		}
		return;
	}
	if(this->bOrdering)
	{
		if(iItem >= 0 && !this->Items[iItem].Number.IsEmpty())
		{
			this->pOwner->GiveOrder(Name);
		}
		return;
	}
	if(!this->sTool.IsEmpty())
	{
		this->eAction = DESIGN_NEW;
		return;
	}
	this->iHandle = this->HandleAt(pMouse->iX, pMouse->iY);
	if(this->iHandle >= 0)
	{
		this->eAction = DESIGN_SIZE;
		this->rStart = this->Bounds(this->Selected.Count() ? this->Selected[0] : String());
		return;
	}
	if(iItem < 0)
	{
		if(!bAdd)
		{
			this->Select(String());
		}
		this->eAction = DESIGN_BOX;
		return;
	}
	if(bAdd || !this->IsSelected(Name))
	{
		this->Select(Name, bAdd);
	}
	this->eAction = (this->IsSelected(Name) && this->Items[iItem].pControl && !this->Items[iItem].bDocked) ? DESIGN_PRESSED : DESIGN_NONE;
}

void DesignSurface::OnMouseMove(const MOUSEEVENT *pMouse)
{
	const int iDeltaX = pMouse->iX - this->iPressX;
	const int iDeltaY = pMouse->iY - this->iPressY;
	const bool bFree = (pMouse->uModifiers & KEYMOD_ALT) != 0;
	const bool bFar = iDeltaX * iDeltaX + iDeltaY * iDeltaY >= DRAG_START * DRAG_START;
	if(!(pMouse->uButtons & MOUSEBUTTON_LEFT))
	{
		return;
	}
	if(this->eAction == DESIGN_PRESSED && bFar)
	{
		this->BeginMove();
	}
	if(this->eAction == DESIGN_MOVE)
	{
		this->MoveTo(iDeltaX, iDeltaY, bFree);
		const int iUnder = this->ItemAt(pMouse->iX, pMouse->iY, true, true);
		const int iMain = this->IndexOf(this->Selected[this->Selected.Count() - 1]);
		this->iTarget = (iUnder != this->Items[iMain].iParent) ? iUnder : NO_TARGET;
	}
	else if(this->eAction == DESIGN_SIZE)
	{
		this->SizeTo(iDeltaX, iDeltaY, bFree);
	}
	else if((this->eAction == DESIGN_PART || this->eAction == DESIGN_EDGE) && bFar)
	{
		this->DragPart(pMouse->iX, pMouse->iY);
	}
	else if(this->eAction == DESIGN_BOX || this->eAction == DESIGN_NEW)
	{
		this->rBox = Between(this->iPressX, this->iPressY, pMouse->iX, pMouse->iY);
		this->Invalidate();
	}
	this->pOwner->ShowPlace();
}

void DesignSurface::OnMouseUp(const MOUSEEVENT *pMouse)
{
	const DESIGNACTION eDone = this->eAction;
	if(!(pMouse->uChanged & MOUSEBUTTON_LEFT) || eDone == DESIGN_NONE)
	{
		return;
	}
	this->eAction = DESIGN_NONE;
	this->Guides[0] = this->Guides[1] = Rect();
	this->Invalidate();
	switch(eDone)
	{
		case DESIGN_MOVE:
			this->EndMove();
			break;
		case DESIGN_SIZE:
			if(this->Store())
			{
				this->pOwner->Commit();
			}
			break;
		case DESIGN_PART:
			this->EndPart(pMouse->iX, pMouse->iY);
			break;
		case DESIGN_EDGE:
		{
			//A panel is dragged at its left, because it stays at the right.
			const bool bPanel = this->Pressed.pOwnerType->sPart && strcmp(this->Pressed.pOwnerType->sPart, "StatusBarPanel") == 0;
			const int iDelta = bPanel ? this->iPressX - pMouse->iX : pMouse->iX - this->iPressX;
			if(iDelta != 0)
			{
				char sWidth[16];
				snprintf(sWidth, sizeof(sWidth), "%d", Max(this->Pressed.rArea.iWidth + iDelta, MIN_PART_WIDTH));
				this->pOwner->SetProperty("Width", String(sWidth));
			}
			break;
		}
		case DESIGN_BOX:
			if(this->rBox.iWidth >= DRAG_START || this->rBox.iHeight >= DRAG_START)
			{
				this->EndBox((pMouse->uModifiers & (KEYMOD_CTRL | KEYMOD_SHIFT)) != 0);
			}
			break;
		case DESIGN_NEW:
		{
			const bool bSized = this->rBox.iWidth >= DRAG_START && this->rBox.iHeight >= DRAG_START;
			const String Container = this->ContainerAt(this->rBox.iX, this->rBox.iY);
			int iLeft = this->rBox.iX;
			int iTop = this->rBox.iY;
			int iRight = this->rBox.Right();
			int iBottom = this->rBox.Bottom();
			this->PlaceIn(Container, &iLeft, &iTop);
			this->PlaceIn(Container, &iRight, &iBottom);
			const String Type = this->sTool;
			this->pOwner->AddControl(Type, Container, bSized ? Between(iLeft, iTop, iRight, iBottom) : Rect(iLeft, iTop, 0, 0));
			break;
		}
		default:
			break;
	}
}

void DesignSurface::OnDoubleClick(void)
{
	Control::OnDoubleClick();
	this->eAction = DESIGN_NONE;
	if(!this->bOrdering && this->sTool.IsEmpty() && !this->pOwner->IsEditing())
	{
		this->pOwner->OpenHandler();
	}
}

void DesignSurface::OnDragged(Component *pSender)
{
	if(this->pOwner->IsToolDragged())
	{
		this->FindForm()->SetDragEffect(DRAG_COPY);
		this->FindForm()->SetDragText(this->sTool.Text());
	}
}

void DesignSurface::OnDropped(Component *pSender)
{
	if(this->pOwner->IsToolDragged())
	{
		int iX = this->FindForm()->DragX();
		int iY = this->FindForm()->DragY();
		const String Container = this->ContainerAt(iX, iY);
		this->PlaceIn(Container, &iX, &iY);
		const String Type = this->sTool;
		(void)this->Focus();
		this->pOwner->AddControl(Type, Container, Rect(iX, iY, 0, 0));
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The keys.

void DesignSurface::MoveByKey(int iX, int iY, bool bSize)
{
	const List<String> Names = this->Outermost();
	if(!this->Selected.Count() && bSize)
	{
		this->Canvas.SetSize(Max(this->Canvas.Width() + iX, MIN_SIZE), Max(this->Canvas.Height() + iY, MIN_SIZE));
	}
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		const Rect rOld = this->Bounds(Names[uName]);
		this->SetItemBounds(this->IndexOf(Names[uName]), bSize ? Rect(rOld.iX, rOld.iY, rOld.iWidth + iX, rOld.iHeight + iY)
			: Rect(rOld.iX + iX, rOld.iY + iY, rOld.iWidth, rOld.iHeight));
	}
	if(this->Store())
	{
		this->pOwner->Commit();
	}
}

bool DesignSurface::OnKeyDown(const KEYPRESS *pKey)
{
	const bool bControl = (pKey->uModifiers & KEYMOD_CTRL) != 0;
	const bool bShift = (pKey->uModifiers & KEYMOD_SHIFT) != 0;
	const int iStep = bControl ? DESIGN_GRID : 1;
	if(pKey->uModifiers & KEYMOD_ALT)
	{
		return false;
	}
	if(this->eAction != DESIGN_NONE && pKey->uKey != KEY_ESCAPE)
	{
		return true; //Nothing else while something is dragged.
	}
	if(this->eAction == DESIGN_NONE && !this->bOrdering && this->pOwner->PartKey(pKey))
	{
		return true;
	}
	switch(pKey->uKey)
	{
		case KEY_ARROWLEFT:		this->MoveByKey(-iStep, 0, bShift);	return true;
		case KEY_ARROWRIGHT:	this->MoveByKey(iStep, 0, bShift);	return true;
		case KEY_ARROWUP:		this->MoveByKey(0, -iStep, bShift);	return true;
		case KEY_ARROWDOWN:		this->MoveByKey(0, iStep, bShift);	return true;
		case KEY_DELETE:		this->pOwner->Delete();				return true;
		case KEY_TAB:
			if(bControl)
			{
				return false;
			}
			this->SelectNext(bShift ? -1 : 1);
			return true;
		case KEY_RETURN:		this->pOwner->EditProperties();		return true;
		case KEY_D:
			if(bControl)
			{
				this->SetOrdering(!this->bOrdering);
			}
			return bControl;
		case KEY_ESCAPE:
			if(this->eAction != DESIGN_NONE)
			{
				this->Cancel();
			}
			else if(this->bOrdering)
			{
				this->SetOrdering(false);
			}
			else if(!this->sTool.IsEmpty())
			{
				this->pOwner->PickTool(String());
			}
			else if(this->Selected.Count())
			{
				//To what it is on.
				const int iItem = this->IndexOf(this->Selected[this->Selected.Count() - 1]);
				this->Select((this->Items[iItem].iParent >= 0) ? this->Items[this->Items[iItem].iParent].Name : String());
			}
			return true;
		default:
			return false;
	}
}

void DesignSurface::SetTool(const String &Type)
{
	this->sTool = Type;
}

void DesignSurface::SetGrid(bool bGrid)
{
	this->Canvas.bGrid = bGrid;
	this->Invalidate();
}

void DesignSurface::SetOrdering(bool bOrdering)
{
	this->bOrdering = bOrdering;
	this->pOwner->BeginOrder();
	this->Invalidate();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Drawing.

void DesignSurface::OnPaint(Painter *pPainter)
{
	Control::OnPaint(pPainter);
	const FormItem &Form = this->pOwner->File()->Form;
	const Rect rForm = this->FormArea();
	pPainter->FillRect(rForm.iX + 3, rForm.iY + 3, rForm.iWidth, rForm.iHeight, COLOR_BORDER);
	pPainter->FillRect(rForm, COLOR_FACE);
	pPainter->DrawRect(rForm, COLOR_FRAME);
	if(this->TitleHeight())
	{
		pPainter->FillRect(rForm.iX + FRAME_SIZE, rForm.iY + FRAME_SIZE, rForm.iWidth - 2 * FRAME_SIZE, FORM_TITLE_HEIGHT, COLOR_TITLE);
		static const char * const gButtons[] = { "CanClose", "CanMaximize", "CanMinimize" };
		int iX = rForm.Right() - 22;
		const int iMiddle = rForm.iY + FRAME_SIZE + FORM_TITLE_HEIGHT / 2;
		for(int iButton = 0; iButton < 3; iButton++)
		{
			if(Form.Value(gButtons[iButton]).Is("false"))
			{
				continue;
			}
			if(iButton == 0)
			{
				pPainter->DrawLine(iX, iMiddle - 5, iX + 9, iMiddle + 4, COLOR_TITLE_TEXT);
				pPainter->DrawLine(iX, iMiddle + 4, iX + 9, iMiddle - 5, COLOR_TITLE_TEXT);
			}
			else if(iButton == 1)
			{
				pPainter->DrawRect(iX, iMiddle - 5, 10, 10, COLOR_TITLE_TEXT);
			}
			else{
				pPainter->FillRect(iX, iMiddle + 3, 10, 1, COLOR_TITLE_TEXT);
			}
			iX -= 34;
		}
		int iText = rForm.iX + 8;
		const Image *pIcon = this->pOwner->FormIcon();
		if(pIcon)
		{
			pPainter->DrawImage(Rect(rForm.iX + 5, iMiddle - FORM_ICON_SIZE / 2, FORM_ICON_SIZE, FORM_ICON_SIZE), pIcon);
			iText = rForm.iX + 5 + FORM_ICON_SIZE + 5;
		}
		pPainter->DrawTextFit(iText, rForm.iY + FRAME_SIZE + (FORM_TITLE_HEIGHT - Painter::LineHeight()) / 2, Form.Value("Text").Text(), COLOR_TITLE_TEXT,
			iX - iText);
	}
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		if(!this->Items[uItem].pControl)
		{
			const Rect rItem = this->AreaOf(uItem);
			pPainter->FillRect(rItem, COLOR_CONTENT);
			pPainter->DrawRect(rItem, COLOR_BORDER);
			pPainter->DrawTextAligned(Rect(rItem.iX + 4, rItem.iY + (TRAY_HEIGHT - Painter::LineHeight()) / 2, rItem.iWidth - 8, Painter::LineHeight()),
				this->Items[uItem].Name.Text(), COLOR_TEXT, TEXTALIGN_CENTER);
		}
	}
}

void DesignSurface::PaintOver(Painter *pPainter)
{
	const FormFile *pFile = this->pOwner->File();
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		const DESIGNITEM &Item = this->Items[uItem];
		const FormItem *pItem = pFile->Find(Item.Name.Text());
		const Rect rItem = this->GrabAreaOf(uItem);
		const bool bNoSize = this->AreaOf(uItem).IsEmpty();
		//These can have nothing to see, but they are there.
		static const char gUnseen[] = "Panel Picture ImageBox Splitter Label";
		if(Item.pControl && pItem && (bNoSize || InStr(Item.pType->sName, gUnseen) >= 0 || pItem->Value("Visible").Is("false")) && Item.pType->sName[0])
		{
			if(!pItem->Type.Is("Label") || bNoSize || pItem->Value("Visible").Is("false"))
			{
				pPainter->DrawFocusRect(rItem.iX, rItem.iY, rItem.iWidth, rItem.iHeight, COLOR_GRAY_TEXT);
			}
		}
		if(this->bOrdering && !Item.Number.IsEmpty())
		{
			const char *sNumber = Item.Number.Text();
			const Rect rNumber(rItem.iX, rItem.iY, Painter::TextWidth(sNumber) + 8, Painter::LineHeight() + 2);
			const bool bGiven = this->pOwner->HasOrder(Item.Name);
			pPainter->FillRect(rNumber, bGiven ? COLOR_CONTENT : COLOR_SELECT);
			pPainter->DrawRect(rNumber, COLOR_SELECT);
			pPainter->DrawText(rNumber.iX + 4, rNumber.iY + 1, sNumber, bGiven ? COLOR_TEXT : COLOR_SELECT_TEXT);
		}
		else if(this->IsSelected(Item.Name))
		{
			pPainter->DrawRect(rItem.iX - 1, rItem.iY - 1, rItem.iWidth + 2, rItem.iHeight + 2, COLOR_SELECT);
		}
	}
	if(this->eAction == DESIGN_MOVE && this->iTarget != NO_TARGET)
	{
		const Rect rTarget = (this->iTarget >= 0) ? this->AreaOf(this->iTarget) : this->Canvas.Bounds();
		pPainter->DrawRect(rTarget, COLOR_ERROR);
		pPainter->DrawRect(rTarget.iX + 1, rTarget.iY + 1, rTarget.iWidth - 2, rTarget.iHeight - 2, COLOR_ERROR);
	}
	if(!this->bOrdering)
	{
		this->Parts.Paint(pPainter);
	}
	for(int iGuide = 0; iGuide < 2; iGuide++)
	{
		if(!this->Guides[iGuide].IsEmpty())
		{
			pPainter->FillRect(this->Guides[iGuide], COLOR_ERROR);
		}
	}
	if(this->eAction == DESIGN_BOX || this->eAction == DESIGN_NEW)
	{
		pPainter->BlendRect(this->rBox, COLOR_SELECT, 40);
		pPainter->DrawRect(this->rBox, COLOR_SELECT);
	}
	for(int iHandle = 0; iHandle < 8 && this->CanSize(); iHandle++)
	{
		const Rect rHandle = this->HandleArea(iHandle);
		const bool bHas = this->Selected.Count() || (iHandle >= 3 && iHandle <= 5);
		pPainter->FillRect(rHandle, bHas ? COLOR_CONTENT : COLOR_SCROLL);
		pPainter->DrawRect(rHandle, bHas ? COLOR_SELECT : COLOR_BORDER);
	}
	//With several, the main one has full corners: the others are aligned with it.
	for(int iHandle = 0; iHandle < 8 && this->Selected.Count() > 1 && !this->bOrdering; iHandle += 2)
	{
		pPainter->FillRect(this->HandleArea(iHandle), COLOR_SELECT);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
