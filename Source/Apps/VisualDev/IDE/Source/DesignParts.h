////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNPARTS_H_
#define _VISUALDEV_DESIGNPARTS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignParts: where the parts of the controls are in the forms designer: the menus, the buttons of a ToolBar, the panels of a StatusBar and the columns
        of a list.

        The controls display their parts themselves. Only a menu that drops down is drawn here, because in the designer it is no form of its own. It is
            open while one of its items, or the control, is selected, and has a line "Type here" for a new item.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "Common/FormFiles/FormFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class DesignSurface;
class FormDesigner;

typedef struct _tag_Design_Part {
	String Name;					//Empty for the place of a new one.
	String Owner;					//The control, or the item with a submenu.
	const CONTROLTYPE *pOwnerType;
	uint uIndex;					//In its owner.
	Rect rArea;						//On the surface.
	Rect rMenu;						//The menu that it is a line of. Empty if it is not in one.
} DESIGNPART;

class DesignParts {
public:
	DesignParts(DesignSurface *pSurface, FormDesigner *pOwner) { this->pSurface = pSurface; this->pOwner = pOwner; }

	List<DESIGNPART> All(void);								//That can be seen now. A later one is over the others.
	bool At(int iX, int iY, DESIGNPART *pOut);				//False if there is none.
	bool IsOnMenu(int iX, int iY);							//Also beside its lines.
	bool FindNew(const String &Owner, DESIGNPART *pOut);	//The place of a new one in this owner. False if it can not be seen.
	bool Find(const String &Name, DESIGNPART *pOut);
	//Where a part goes that is dropped there. pLine is what is drawn for it. False if it can not be there.
	bool DropAt(const String &Name, int iX, int iY, String *pTarget, uint *pPlace, Rect *pLine);
	bool IsOnEdge(const DESIGNPART &Part, int iX);			//Where its width is dragged.
	Rect Bounds(void);										//Of the menus that are open, empty without one.

	void Paint(Painter *pPainter);

	static bool IsDown(const DESIGNPART &Part) { return !Part.rMenu.IsEmpty(); }	//They are below each other, not in a row.
	static bool Accepts(const CONTROLTYPE *pOwner, const FormItem &Part);

private:
	void AddBar(const FormItem &Item, uint uItem, bool bOpen, List<DESIGNPART> *pOut);
	void AddMenu(const FormItem &Owner, int iX, int iY, List<DESIGNPART> *pOut);
	bool IsOpen(const String &Name);						//It is selected, or something in it.
	void PaintLine(Painter *pPainter, const DESIGNPART &Part);

	DesignSurface *pSurface;
	FormDesigner *pOwner;
	List<String> Chain;										//What is selected, and what that is in. Only during All().
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
