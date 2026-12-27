////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROPERTYFORMS_H_
#define _VISUALDEV_PROPERTYFORMS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The dialogs of the forms designer: a text of several lines, a color, an icon, a shortcut, and a control of the application.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "Dialogs.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class LinesForm : public DialogForm {
public:
	LinesForm(const String &Title, const String &Hint, const String &Text);
	String Entered(void);				//After DIALOG_OK. Lines end with "\n", but not the last one.

private:
	Label HintLabel;
	TextEditor Lines;
};

//One of the theme, which follows the user, or always the same.
class ColorForm : public DialogForm {
public:
	ColorForm(const String &Title, const String &Value);
	virtual ~ColorForm(void);
	const String &Value(void) const { return this->Chosen; }	//After DIALOG_OK, as in the file.

private:
	void OnKind(Component *pSender);
	void OnActivated(Component *pSender);
	void OnOk(Component *pSender);

	RadioButton ThemeButton;
	RadioButton FixedButton;
	ListBox Names;
	ColorPicker Picker;
	List<Image *> Samples;
	String Chosen;
};

//One of System\Icons.
class IconForm : public DialogForm {
public:
	IconForm(const String &Value);
	String Chosen(void) { return String(this->Icons.SelectedText()); }	//After DIALOG_OK.

private:
	void Fill(const String &Selected);
	void OnFilter(Component *pSender);
	void OnActivated(Component *pSender);
	void OnOk(Component *pSender);

	Label FilterLabel;
	TextBox Filter;
	ListBox Icons;
	List<String> Names;					//All of them.
};

//Displays the keys that are pressed.
class ShortcutBox : public Control {
public:
	virtual const char *TypeName(void) { return "ShortcutBox"; }
	ShortcutBox(void);

protected:
	virtual void OnPaint(Painter *pPainter);
	virtual bool TakesKey(const KEYPRESS *pKey);
	virtual bool OnKeyDown(const KEYPRESS *pKey);
	virtual void OnMouseDown(const MOUSEEVENT *) { (void)this->Focus(); }
	virtual void OnTextChanged(void);
};

class ShortcutForm : public DialogForm {
public:
	ShortcutForm(const String &Value);
	String Entered(void) { return String(this->Keys.Text()); }	//After DIALOG_OK. Empty for none.

private:
	void OnNone(Component *pSender);

	Label HintLabel;
	ShortcutBox Keys;
	Button NoneButton;
};

class OwnControlForm : public DialogForm {
public:
	OwnControlForm(void);
	String Class(void) { return String(this->ClassBox.Text()); }
	String Header(void) { return String(this->HeaderBox.Text()); }

private:
	void OnTyped(Component *pSender);
	void OnOk(Component *pSender);

	Label ClassLabel;
	TextBox ClassBox;
	Label HeaderLabel;
	TextBox HeaderBox;
	String Suggested;					//The header as it was made from the class.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
