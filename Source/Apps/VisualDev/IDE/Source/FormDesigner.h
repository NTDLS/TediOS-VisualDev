////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FORMDESIGNER_H_
#define _VISUALDEV_FORMDESIGNER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FormDesigner: a .form file as the form itself, with a toolbox at the left and the properties at the right.

        The text in the CodeEditor stays what counts. Read() makes the form from it, and each change writes the text again, as one step to undo. So saving
            and undoing are the same as for a text.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "../../Project/FormFile.h"
#include "CodeEditor.h"
#include "DesignSurface.h"
#include "PropertyPane.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum DESIGNCOMMAND {
	COMMAND_LEFT = 0,			//Aligned with the main one.
	COMMAND_RIGHT,
	COMMAND_TOP,
	COMMAND_BOTTOM,
	COMMAND_WIDTH,				//As wide as the main one.
	COMMAND_HEIGHT,
	COMMAND_SIZE,
	COMMAND_CENTER_X,			//All of them together, in the middle of what they are on.
	COMMAND_CENTER_Y,
	COMMAND_SPACE_X,			//The same space between them.
	COMMAND_SPACE_Y,
	COMMAND_FRONT,
	COMMAND_BACK
};

class FormDesigner : public Control, public EditTarget {
public:
	virtual const char *TypeName(void) { return "FormDesigner"; }
	FormDesigner(CodeEditor *pEditor);			//Not owned.
	virtual ~FormDesigner(void);

	bool Read(const String &Path, String *pWhy, uint *pLine);	//The text. False with the reason and the line: it stays as it was.
	void SetResources(const String &Path);		//The file with the images, empty without one. Reads them again.
	void Undo(bool bRedo);
	void EditProperties(void) { this->Pane.EditValues(); }
	void FocusSurface(void) { (void)this->Surface.Focus(); }
	bool HasKeys(void) { return this->Surface.Focused(); }		//And no box in which the user types.
	EditTarget *Target(void);					//For the items of the menu: that box, or this. NULL if both do not have the keys.

	EventHandler PlaceChanged;					//What is selected, or where it is.
	String PlaceText(void);
	EventHandler HandlerWanted;					//The user wants to see a function of the form.
	const String &Handler(void) const { return this->Wanted; }	//During it. Empty for only the code of the form.
	EventHandler TextWanted;					//The user wants to see the file.

	//EditTarget
	virtual bool CanCut(void) { return this->Selection().Count() > 0; }
	virtual bool CanCopy(void) { return this->CanCut(); }
	virtual bool CanPaste(void);
	virtual void Cut(void);
	virtual void Copy(void);
	virtual void Paste(void);
	virtual void SelectAll(void) { this->Surface.SelectAll(); }

	//For the surface and the pane:
	FormFile *File(void) { return &this->Form; }
	const List<String> &Selection(void) const { return this->Surface.Selection(); }
	List<FormItem *> SelectedItems(void);		//The form when nothing is selected. The main one is the last one.
	void Select(const String &Name) { this->Surface.Select(Name); }
	Rect MainBounds(void);
	Rect SizeOf(const FormItem &Item);			//Of one without a place on the screen: what the file says, or a usual size.
	void OnSelection(void);
	void ShowPlace(void) { this->PlaceChanged.Raise(this); }
	void Warn(const String &Text);

	void Commit(void);							//The FormFile was changed: the text and the surface get it.
	void AddControl(String Type, const String &Container, const Rect &rPlace);	//Without a size: the usual one.
	void MoveInto(const String &Name, const String &Container, const String &Location);	//Commit() is for the caller.
	void Delete(void);
	bool Rename(const String &New, String *pWhy);
	void SetProperty(const String &Name, const String &Value);	//Of all that are selected. Empty: not in the file any more.
	void OpenHandler(const String &Event = String());		//The function for this event, a new one if there is none. Empty for the usual event.
	String HandlerFor(const String &Event);		//The name of that function.
	List<String> Handlers(void);				//Of all events of the form.
	List<String> Buttons(void);
	List<String> ImageNames(void);
	Image *FindImage(const String &Name);		//NULL if there is none.
	void PickTool(const String &Type);			//Empty for the pointer.
	bool IsToolDragged(void);
	void BeginOrder(void) { this->Ordered.Clear(); }
	void GiveOrder(const String &Name);			//It comes next on its parent.
	bool HasOrder(const String &Name) const;

protected:
	virtual void OnResize(void);

private:
	typedef struct _tag_Design_Image { String Name; String Path; Image *pImage; } DESIGNIMAGE;	//pImage is NULL until it is needed.

	void AddMenu(void);
	void Layout(void);
	void WriteText(void);
	String NewName(const String &Type, const List<String> &Taken);
	void NameCopies(FormItem *pItem, List<String> *pTaken);
	void Arrange(DESIGNCOMMAND eCommand);
	void Order(bool bFront);
	void OnTool(Component *pSender);
	void OnToolDrag(Component *pSender);
	void OnToolActivated(Component *pSender);
	void OnBar(Component *pSender);
	void OnScroll(Component *pSender);
	void OnMenu(Component *pSender);
	void OnCommand(Component *pSender);
	void OnHandlerItem(Component *pSender) { this->OpenHandler(); }
	void OnCutItem(Component *pSender) { this->Cut(); }
	void OnCopyItem(Component *pSender) { this->Copy(); }
	void OnPasteItem(Component *pSender) { this->Paste(); }
	void OnDeleteItem(Component *pSender) { this->Delete(); }
	void OnGridItem(Component *pSender) { this->Surface.SetGrid(!this->Surface.Grid()); }
	void OnOrderItem(Component *pSender) { this->Surface.SetOrdering(!this->Surface.Ordering()); }
	void OnTextItem(Component *pSender) { this->TextWanted.Raise(this); }

	CodeEditor *pEditor;
	FormFile Form;
	ListBox Tools;
	Splitter ToolBar;
	DesignSurface Surface;
	ScrollBar VBar;
	ScrollBar HBar;
	Splitter PaneBar;
	PropertyPane Pane;
	int iToolWidth;
	int iPaneWidth;
	List<DESIGNIMAGE> Images;
	List<String> Ordered;						//Those that have their place already, see DesignSurface::SetOrdering().
	String Wanted;

	ContextMenu Menu;
	MenuItem *pCutItem;
	MenuItem *pCopyItem;
	MenuItem *pPasteItem;
	MenuItem *pDeleteItem;
	MenuItem *pGridItem;
	MenuItem *pOrderItem;
	List<MenuItem *> Commands;					//The tag is a DESIGNCOMMAND.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
