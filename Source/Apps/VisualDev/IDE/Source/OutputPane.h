////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OUTPUTPANE_H_
#define _VISUALDEV_OUTPUTPANE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    OutputPane: the tabs at the bottom, with what the compiler says, what the application prints, and what was found. A line in it can have a place
        in a file, like "Source\Main.cpp:12:5: error: ...": LineActivated is raised when it is double clicked, or for Enter.
    A right click on a tab's contents has a menu that copies them and one that clears them.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Menu.h"
#include "Common/Forms/TabStrip.h"
#include "Common/Scintilla/ScintillaEditor.h"
#include "Common/BuildTools/Strings.h"
#include "ErrorList.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define OUTPUT_TOGGLE_WIDTH		30	//Left free at the right of the tabs, for the button that collapses the pane.

enum OUTPUTTAB {
	OUTPUT_BUILD = 0,
	OUTPUT_DEBUG,
	OUTPUT_FIND,
	OUTPUT_COUNT,
	OUTPUT_ERRORS = OUTPUT_COUNT	//The Error List, which has no text.
};

//A place in a file that a line of the output is about.
typedef struct _tag_Output_Place {
	String Path;		//As it is in the line.
	int iLine;			//From 1.
	int iColumn;		//From 1, 0 if it does not say.
	bool bError;
	bool bWarning;
} OUTPUTPLACE;

class OutputView : public ScintillaEditor {
public:
	OutputView(void);

	void ClearText(void);
	void Append(const char *sText);		//At the end, and scrolls there.
	void SetColors(bool bColors) { this->bColors = bColors; }	//For the lines with errors, warnings and titles.

	EventHandler LineActivated;

protected:
	virtual void OnDoubleClick(void);
	virtual bool OnKeyDown(const KEYPRESS *pKey);

private:
	void ColorLines(int iFirst);		//From this line to the end.

	bool bColors;
};

class OutputPane : public Control {
public:
	OutputPane(void);

	void Show(OUTPUTTAB eTab);
	OUTPUTTAB Current(void) { return (this->Tabs.SelectedIndex() == 0) ? OUTPUT_ERRORS : (OUTPUTTAB)(this->Tabs.SelectedIndex() - 1); }	//It comes first.
	OutputView *View(OUTPUTTAB eTab) { return &this->Views[eTab]; }	//Not for OUTPUT_ERRORS.
	Control *CurrentControl(void) { return (this->Current() == OUTPUT_ERRORS) ? this->Errors.Rows() : &this->Views[this->Current()]; }	//For the focus.
	void ClearText(OUTPUTTAB eTab) { this->Views[eTab].ClearText(); }
	void Append(OUTPUTTAB eTab, const char *sText) { this->Views[eTab].Append(sText); }
	String Line(OUTPUTTAB eTab, int iLine);
	int LineCount(OUTPUTTAB eTab) { return this->Views[eTab].LineCount(); }
	void SelectLine(OUTPUTTAB eTab, int iLine);
	void SetTextFont(const Font *pFont);	//Of all views, NULL for the one of TightOS.

	static bool FindPlace(const String &Line, OUTPUTPLACE *pOut);	//False if it has none.
	static bool ReadError(const String &Line, ERRORENTRY *pOut);	//Of the build, without the project. False if it is no error or warning.
	//"3>" at the start of a line is the number of its project, 0 without one. *psText is what comes after it.
	static uint ReadNumberOf(const char **psText);

	ErrorList Errors;

	EventHandler LineActivated;		//The cursor of the current view is in the line.
	EventHandler TabClicked;		//Also on the tab that is selected already.
	EventHandler ErrorsCleared;		//The user cleared the Error List.

protected:
	virtual void OnResize(void);

private:
	void OnTab(Component *pSender);
	void OnMenu(Component *pSender);	//Enables its items for the current tab.
	void OnCopy(Component *pSender);
	void OnClear(Component *pSender);
	void OnTabClick(Component *pSender) { this->TabClicked.Raise(this); }
	void OnActivated(Component *pSender) { this->LineActivated.Raise(this); }

	TabStrip Tabs;
	OutputView Views[OUTPUT_COUNT];
	ContextMenu Menu;					//Of all tabs.
	MenuItem *CopyItem;
	MenuItem *ClearItem;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
