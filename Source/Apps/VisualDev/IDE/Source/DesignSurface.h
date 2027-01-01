////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNSURFACE_H_
#define _VISUALDEV_DESIGNSURFACE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignSurface: the form in the designer, with its real controls. They are only displayed: the mouse and the keys select, move and resize them here.

        The parts of a control, like the items of a menu, can be selected too, but only one at a time and nothing else with it. See DesignParts.h.

        Build() makes the controls from the FormFile of the FormDesigner. A drag moves the controls themselves, and what it did is written to the FormFile
            when the button is released.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "Common/FormFiles/FormFile.h"
#include "DesignParts.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define DESIGN_GRID		8			//Pixels between its dots.

class FormDesigner;
class DesignSurface;

//The inside of the form, with the dots.
class DesignCanvas : public Control {
public:
	virtual const char *TypeName(void) { return "DesignCanvas"; }
	DesignCanvas(void) { this->bGrid = true; }
	bool bGrid;

protected:
	virtual void OnPaint(Painter *pPainter);
};

//Over all controls: what is selected.
class DesignOverlay : public Control {
public:
	virtual const char *TypeName(void) { return "DesignOverlay"; }
	DesignSurface *pSurface;

protected:
	virtual void OnPaint(Painter *pPainter);
};

//A control on the surface.
typedef struct _tag_Design_Item {
	String Name;
	const CONTROLTYPE *pType;
	Control *pControl;		//NULL for one that can not be seen, like a Timer.
	Rect rBuilt;			//Where the file has it, in its parent.
	int iParent;			//The Panel that it is on, -1 for the form.
	String Number;			//In the order of Tab: "2.1" is the first one on the second. Empty for what is not in it.
	bool bDocked;			//The form decides where it is, see FormFile::IsDocked().
} DESIGNITEM;

enum DESIGNACTION {
	DESIGN_NONE = 0,
	DESIGN_PRESSED,			//On a control. It is dragged after a few pixels.
	DESIGN_MOVE,
	DESIGN_SIZE,
	DESIGN_BOX,				//Selects what it touches.
	DESIGN_NEW,				//Where a new control will be.
	DESIGN_PART,			//On a part, which can be dragged to another place.
	DESIGN_EDGE				//Of a column or panel, for its width.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class DesignSurface : public Control {
public:
	virtual const char *TypeName(void) { return "DesignSurface"; }
	DesignSurface(FormDesigner *pOwner);
	virtual ~DesignSurface(void);

	void Build(void);								//From the FormFile. What is selected stays, if it is still there.
	void SetScroll(int iX, int iY);
	int ContentWidth(void);							//What there is to scroll.
	int ContentHeight(void);

	//The names of the selected controls. The last one is the main one: the others are aligned with it. None: the form is selected.
	const List<String> &Selection(void) const { return this->Selected; }
	void Select(const String &Name, bool bAdd = false);		//Empty for the form. bAdd: with the others, or not any more if it was selected.
	void SetSelection(const List<String> &Names);
	void SelectAll(void);							//What is on the same parent.
	bool IsSelected(const String &Name) const;
	List<String> Outermost(void);					//Of the selected ones, those that are not on another selected one.

	int IndexOf(const String &Name);				//-1 if there is none.
	const DESIGNITEM &Item(uint uItem) const { return this->Items[uItem]; }
	uint ItemCount(void) const { return this->Items.Count(); }
	Rect SelectedArea(void);						//Of the last one that is selected. Empty for the form itself.
	Rect AreaOf(uint uItem);						//On the surface.
	//Where the mouse finds it, and its frame is drawn: at least GRAB_SIZE each way, also for a control without a size, like an empty label.
	Rect GrabAreaOf(uint uItem);
	Rect ContentArea(void);							//The same, of what the bars leave of the form.
	Rect Bounds(const String &Name);				//Now, in its parent. The size of the form when it is empty.
	void SetItemBounds(uint uItem, const Rect &rNew);	//Until Store().
	bool Store(void);								//What was moved or resized, to the FormFile. False if nothing was.
	String ContainerAt(int iX, int iY);				//The Panel there, empty for the form.
	void PlaceIn(const String &Container, int *pX, int *pY);	//From the surface to a place in it, on the grid.

	void SetTool(const String &Type);				//The next click or drag places one. Empty for selecting.
	const String &Tool(void) const { return this->sTool; }
	void SetGrid(bool bGrid);						//The dots, and that things are placed on them.
	bool Grid(void) const { return this->Canvas.bGrid; }
	void SetOrdering(bool bOrdering);				//The numbers are displayed, and clicks give the order of Tab.
	bool Ordering(void) const { return this->bOrdering; }

	void PaintOver(Painter *pPainter);				//For the DesignOverlay.

	DesignParts Parts;

protected:
	virtual void OnPaint(Painter *pPainter);
	virtual void OnMouseDown(const MOUSEEVENT *pMouse);
	virtual void OnMouseMove(const MOUSEEVENT *pMouse);
	virtual void OnMouseUp(const MOUSEEVENT *pMouse);
	virtual void OnDoubleClick(void);
	virtual bool OnKeyDown(const KEYPRESS *pKey);
	virtual void OnResize(void);
	virtual void OnFontChanged(void);

private:
	void Clear(void);
	void AddItems(const FormItem &Parent, Control *pParent, int iParent, const String &Before);
	void Dock(void);								//Gives the bars their place, as the code of the form does.
	void Layout(void);								//The place of the form, with what is scrolled away.
	Rect FormArea(void);							//With its frame, on the surface.
	int TitleHeight(void);
	Rect Area(const String &Name);					//The same. The inside of the form when it is empty.
	int ItemAt(int iX, int iY, bool bContainer = false, bool bNotSelected = false);	//-1 for the form, or outside.
	bool IsUnderSelection(int iItem);				//It is selected, or on something selected.
	int HandleAt(int iX, int iY);					//Of the selected one, -1 if there is none.
	Rect HandleArea(int iHandle);
	bool CanSize(void);								//One is selected, and it has a size.
	void BeginMove(void);
	void MoveTo(int iDeltaX, int iDeltaY, bool bFree);
	void SizeTo(int iDeltaX, int iDeltaY, bool bFree);
	int SnapEdge(int iEdge, int iOther, bool bVertical, bool bFree, Rect *pGuide);	//To another control, or to the grid.
	void EndMove(void);
	void EndBox(bool bAdd);
	void PressPart(const DESIGNPART &Part, int iX);
	void DragPart(int iX, int iY);
	void EndPart(int iX, int iY);
	void Cancel(void);								//What is dragged goes back.
	void MoveByKey(int iX, int iY, bool bSize);
	void SelectNext(int iStep);
	void OnDragged(Component *pSender);				//From the toolbox.
	void OnDropped(Component *pSender);

	FormDesigner *pOwner;
	DesignCanvas Canvas;
	DesignOverlay Overlay;
	List<DESIGNITEM> Items;							//Each one before those on it.
	List<String> Selected;
	List<String> Outer;								//What the selected part is in, from the inside. Empty without one.
	String sTool;
	bool bOrdering;
	int iScrollX;
	int iScrollY;

	DESIGNACTION eAction;
	int iPressX;
	int iPressY;
	int iHandle;									//The corner or side that is dragged: 0 is the top left one, then clockwise.
	List<Rect> Starts;								//Where the Outermost() ones were.
	Rect rStart;									//What is resized.
	Rect rBox;										//What was dragged, on the surface.
	Rect Guides[2];									//Lines to what it is aligned with, on the surface.
	int iTarget;									//The Panel that it will be on, -2 when that does not change.
	DESIGNPART Pressed;								//Of DESIGN_PART and DESIGN_EDGE.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
