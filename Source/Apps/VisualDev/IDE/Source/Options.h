////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OPTIONS_H_
#define _VISUALDEV_OPTIONS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Options: what the user has chosen for the editor and for Visual Dev with Tools > Options, see OptionsForm. It is saved with the other settings.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Application/API/AppSettings.h"
#include "Common/BuildTools/Strings.h"
#include "Common/Scintilla/ScintillaEditor.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class Options {
public:
	Options(void);								//What a new user gets.
	void Load(const AppSettings &Saved);
	void Save(AppSettings *pSaved) const;

	const Font *CodeFont(void) const;			//NULL for the one of TightOS.
	//sLanguage: as for SetLanguage(), NULL for none. Some need tabs, and some can not have any.
	void Apply(ScintillaEditor *pEditor, const char *sLanguage) const;
	String Indent(void) const;					//What one level is in code: a tab, or spaces.

	//The editor.
	String FontName;							//Empty for the one of TightOS.
	int iFontSize;								//0 for the one of TightOS.
	bool bBold;
	bool bOutputFont;							//The output has this font too.
	int iTabSize;
	bool bSpaces;								//In place of tabs.
	bool bLineNumbers;
	bool bFolding;
	bool bCursorLine;
	bool bWrap;
	bool bWhiteSpace;
	bool bGuides;								//Lines that connect what has the same indentation.
	int iRuler;									//A line behind this column, 0 for none.

	//Code.
	bool bAutomatic;							//Completes names while typing.
	bool bChecking;								//Errors while typing.
	bool bDescribing;							//What a name is, at the mouse.
	bool bTrim;									//No spaces at the end of a line in a file that is saved.

	//Everything else.
	bool bOpenLast;								//The last solution, when Visual Dev starts.
	bool bShowOutput;							//When a build starts.
	bool bShowErrors;							//After a build with errors.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
