////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FINDDIALOG_H_
#define _VISUALDEV_FINDDIALOG_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FindDialog: Find, Replace and Find in Files.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"
#include "Common/Scintilla/ScintillaEditor.h"
#include "FindDialogDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum FINDMODE {
	FINDMODE_FIND = 0,
	FINDMODE_REPLACE,
	FINDMODE_FILES
};

//Where Find in Files looks, in the order of the list.
enum FINDSCOPE {
	FINDSCOPE_SOLUTION = 0,
	FINDSCOPE_PROJECT,
	FINDSCOPE_DOCUMENT,
	FINDSCOPE_OPEN
};

//What was looked for the last time. The form changes it.
typedef struct _tag_Find_Settings {
	String Find;
	String Replace;
	uint uFlags;		//FIND_*
	bool bSystem;		//Also in the headers of the SDK.
	FINDSCOPE eScope;
} FINDSETTINGS;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FindDialog : public FindDialogDesign {
public:
	//pEditor: where Replace works, NULL for the others. They only change the settings, after DIALOG_OK the form does the work.
	FindDialog(FINDMODE eMode, FINDSETTINGS *pSettings, ScintillaEditor *pEditor);

private:
	bool Take(void);					//From the controls. False if there is nothing to look for.
	bool FindNext(void);
	void OnOk(Component *pSender);
	void OnReplace(Component *pSender);
	void OnReplaceAll(Component *pSender);

	FINDMODE eMode;
	FINDSETTINGS *pSettings;
	ScintillaEditor *pEditor;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
