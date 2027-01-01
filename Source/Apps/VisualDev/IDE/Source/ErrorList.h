////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_ERRORLIST_H_
#define _VISUALDEV_ERRORLIST_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ErrorList: the errors and warnings of the last build, with a column for each part of them. EntryActivated is raised for a double click or Enter:
        SelectedEntry() is then the one.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/CheckBox.h"
#include "Common/Forms/ComboBox.h"
#include "Common/Forms/ListView.h"
#include "Common/BuildTools/Strings.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

typedef struct _tag_Error_Entry {
	bool bError;		//Otherwise it is a warning.
	String Text;		//Without the place.
	String Project;
	String Path;		//Complete, empty if it is about no file.
	int iLine;			//From 1, 0 for none.
	int iColumn;
} ERRORENTRY;

//Which of them are displayed.
enum ERRORSCOPE {
	ERRORSCOPE_SOLUTION = 0,
	ERRORSCOPE_PROJECT,
	ERRORSCOPE_DOCUMENT
};

class ErrorList : public Control {
public:
	ErrorList(void);
	virtual ~ErrorList(void);

	void ClearEntries(void);
	void AddEntry(const ERRORENTRY &New);	//Not one that is there already: a header is compiled more than once. ShowEntries() displays them.
	void ShowEntries(void);
	const List<ERRORENTRY> &Entries(void) const { return this->All; }
	uint ErrorCount(void) const { return this->uErrors; }
	void SetCurrent(const String &Project, const String &Path);	//Of the tab, for what is only about that.

	const ERRORENTRY *SelectedEntry(void);	//NULL if none is.
	//The selected rows, or all of those that are displayed without a selection, a line each, as the compiler writes them.
	String CopyText(void);
	const ERRORENTRY *Step(int iStep);		//Selects the next (1) or previous (-1) one of those that are displayed. NULL without any.
	Control *Rows(void) { return &this->View; }	//For the focus.

	EventHandler EntryActivated;

protected:
	virtual void OnResize(void);

private:
	void ShowCounts(void);
	void OnFilter(Component *pSender) { this->ShowEntries(); }
	void OnRow(Component *pSender) { this->EntryActivated.Raise(this); }
	void OnSort(Component *pSender) { this->ShowEntries(); }

	List<ERRORENTRY> All;
	StringSet *pKnown;
	uint uErrors;
	String CurrentProject;
	String CurrentPath;
	ComboBox Scope;
	CheckBox Errors;
	CheckBox Warnings;
	ListView View;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
