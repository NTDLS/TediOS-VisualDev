////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_VALUETIP_H_
#define _VISUALDEV_VALUETIP_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ValueTip: the value under the mouse while the application is stopped, when there is something in it: an object, an array, or what a pointer points to.
        The user moves the mouse into it and opens what is in there, like in the list of the variables. A double click on a value changes it.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "ValueList.h"
#include "CodeEditor.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class ValueTip : public ValueList {
public:
	ValueTip(void);

	//At these characters of the editor, which displays it as long as the mouse is there. See ScintillaEditor::ShowTip(). The place is that of the text.
	void Show(CodeEditor *pEditor, long iStart, long iLength, Debugger *pTarget, const STACKFRAME *pFrame, const String &Expression, const String &Path, uint uLine);
	void ShowAgain(void);					//After a value was changed.

protected:
	virtual void OnMouseDown(const MOUSEEVENT *pMouse);
	virtual void OnDoubleClick(void);

private:
	void Fit(void);							//As large as what is in it.
	void OnActivated(Component *pSender);
	void OnEditEnded(Component *pSender);

	CodeEditor *pEditor;
	List<String> Expressions;				//Only one.
	int iNameWidth;
	int iValueWidth;
	int iTypeWidth;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
