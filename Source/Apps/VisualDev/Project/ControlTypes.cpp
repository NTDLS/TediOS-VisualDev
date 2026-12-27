////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CONTROLTYPES_CPP_
#define _VISUALDEV_CONTROLTYPES_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The tables of ControlTypes.h. The order matters: Items before SelectedIndex, and Range before Value.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "ControlTypes.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define LAST_PROPERTY	{ NULL, PROPERTY_TEXT, NULL, NULL }
#define DIALOG_OPTIONS	"None DIALOG_NONE Ok DIALOG_OK Cancel DIALOG_CANCEL Yes DIALOG_YES No DIALOG_NO"

//What all controls have, after their own.
static const PROPERTYTYPE gCommon[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "Location", PROPERTY_PAIR, NULL, NULL },
	{ "Size", PROPERTY_PAIR, NULL, NULL },
	{ "Anchor", PROPERTY_FLAGS, "Left ANCHOR_LEFT Top ANCHOR_TOP Right ANCHOR_RIGHT Bottom ANCHOR_BOTTOM", "Left, Top" },
	{ "BackColor", PROPERTY_COLOR, NULL, NULL },
	{ "ForeColor", PROPERTY_COLOR, NULL, NULL },
	{ "Enabled", PROPERTY_BOOL, NULL, "true" },
	{ "Visible", PROPERTY_BOOL, NULL, "true" },
	{ "TabStop", PROPERTY_BOOL, NULL, NULL },
	{ "AllowDrop", PROPERTY_BOOL, NULL, "false" },
	{ "AllowDropFiles", PROPERTY_BOOL, NULL, "false" },
	{ "ContextMenu", PROPERTY_CONTROL, "ContextMenu", NULL },
	LAST_PROPERTY
};
#define COMMON_EVENTS	"Click DoubleClick TextChanged Resize GotFocus LostFocus ItemDrag DragOver DragLeave DragDrop"

static const PROPERTYTYPE gForm[] = {
	{ "BorderStyle", PROPERTY_OPTION, "None FORMBORDER_NONE Fixed FORMBORDER_FIXED Sizable FORMBORDER_SIZABLE", "Sizable" },
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "ClientSize", PROPERTY_PAIR, NULL, NULL },
	{ "MinimumSize", PROPERTY_PAIR, NULL, NULL },
	{ "CanMinimize", PROPERTY_BOOL, NULL, "true" },
	{ "CanMaximize", PROPERTY_BOOL, NULL, "true" },
	{ "CanClose", PROPERTY_BOOL, NULL, "true" },
	{ "CanActivate", PROPERTY_BOOL, NULL, "true" },
	{ "ShowInTaskbar", PROPERTY_BOOL, NULL, "true" },
	{ "Layer", PROPERTY_OPTION, "Normal 0 Bottom FORM_BOTTOM Topmost FORM_TOPMOST", "Normal" },
	{ "BackColor", PROPERTY_COLOR, NULL, "COLOR_FACE" },
	{ "ForeColor", PROPERTY_COLOR, NULL, "COLOR_TEXT" },
	{ "AllowDrop", PROPERTY_BOOL, NULL, "false" },
	{ "AllowDropFiles", PROPERTY_BOOL, NULL, "false" },
	{ "AcceptButton", PROPERTY_CONTROL, "Button", NULL },
	{ "CancelButton", PROPERTY_CONTROL, "Button", NULL },
	{ "ContextMenu", PROPERTY_CONTROL, "ContextMenu", NULL },
	LAST_PROPERTY
};

static const PROPERTYTYPE gNone[] = { LAST_PROPERTY };

static const PROPERTYTYPE gButton[] = {
	{ "Icon", PROPERTY_ICON, NULL, NULL },
	{ "Image", PROPERTY_IMAGE, NULL, NULL },
	{ "DialogResult", PROPERTY_OPTION, DIALOG_OPTIONS, "None" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gCheckBox[] = {
	{ "AutoSize", PROPERTY_BOOL, NULL, "true" },
	{ "Checked", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gColorPicker[] = {
	{ "Color", PROPERTY_COLOR, NULL, "0x000000" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gComboBox[] = {
	{ "Items", PROPERTY_LINES, NULL, NULL },
	{ "SelectedIndex", PROPERTY_NUMBER, NULL, "-1" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gImageBox[] = {
	{ "Image", PROPERTY_IMAGE, NULL, NULL },
	{ "Panning", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gLabel[] = {
	{ "AutoSize", PROPERTY_BOOL, NULL, "true" },
	{ "TextAlign", PROPERTY_OPTION, "Left TEXTALIGN_LEFT Center TEXTALIGN_CENTER Right TEXTALIGN_RIGHT", "Left" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gLineChart[] = {
	{ "ValueText", PROPERTY_TEXT, NULL, NULL },
	LAST_PROPERTY
};

static const PROPERTYTYPE gListBox[] = {
	{ "Border", PROPERTY_BOOL, NULL, "true" },
	{ "AlignUnits", PROPERTY_BOOL, NULL, "false" },
	{ "MultiSelect", PROPERTY_BOOL, NULL, "false" },
	{ "Items", PROPERTY_LINES, NULL, NULL },
	{ "SelectedIndex", PROPERTY_NUMBER, NULL, "-1" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gListView[] = {
	{ "CheckBoxes", PROPERTY_BOOL, NULL, "false" },
	{ "MultiSelect", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gPanel[] = {
	{ "BorderStyle", PROPERTY_OPTION, "None PANELBORDER_NONE Line PANELBORDER_LINE Group PANELBORDER_GROUP", "None" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gPicture[] = {
	{ "SizeMode", PROPERTY_OPTION, "Normal PICTURE_NORMAL Center PICTURE_CENTER Stretch PICTURE_STRETCH Zoom PICTURE_ZOOM AutoSize PICTURE_AUTOSIZE", "Normal" },
	{ "Border", PROPERTY_BOOL, NULL, "false" },
	{ "Image", PROPERTY_IMAGE, NULL, NULL },
	LAST_PROPERTY
};

static const PROPERTYTYPE gProgressBar[] = {
	{ "Range", PROPERTY_PAIR, NULL, "0, 100" },
	{ "Value", PROPERTY_NUMBER, NULL, "0" },
	{ "ShowText", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gRadioButton[] = {
	{ "AutoSize", PROPERTY_BOOL, NULL, "true" },
	{ "Checked", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gScrollBar[] = {
	{ "Vertical", PROPERTY_CONSTRUCTOR, NULL, "true" },
	{ "Range", PROPERTY_PAIR, NULL, "0, 0" },
	{ "SmallChange", PROPERTY_NUMBER, NULL, "1" },
	{ "Value", PROPERTY_NUMBER, NULL, "0" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gSlider[] = {
	{ "Range", PROPERTY_PAIR, NULL, "0, 100" },
	{ "Steps", PROPERTY_PAIR, NULL, "1, 10" },
	{ "Value", PROPERTY_NUMBER, NULL, "0" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gSplitter[] = {
	{ "Vertical", PROPERTY_CONSTRUCTOR, NULL, "true" },
	{ "Limits", PROPERTY_PAIR, NULL, NULL },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTabStrip[] = {
	{ "CloseButtons", PROPERTY_BOOL, NULL, "false" },
	{ "Items", PROPERTY_LINES, NULL, NULL },
	{ "SelectedIndex", PROPERTY_NUMBER, NULL, "0" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTextBox[] = {
	{ "MaxLength", PROPERTY_NUMBER, NULL, "255" },
	{ "PasswordChar", PROPERTY_CHARACTER, NULL, NULL },
	{ "ReadOnly", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTextEditor[] = {
	{ "LineNumbers", PROPERTY_BOOL, NULL, "false" },
	{ "ReadOnly", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTimer[] = {
	{ "Interval", PROPERTY_NUMBER, NULL, "1000" },
	{ "Enabled", PROPERTY_START, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTreeView[] = {
	{ "MultiSelect", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

//The parts:

static const PROPERTYTYPE gMenu[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	LAST_PROPERTY
};

static const PROPERTYTYPE gMenuItem[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "Shortcut", PROPERTY_SHORTCUT, NULL, NULL },
	{ "Icon", PROPERTY_ICON, NULL, NULL },
	{ "Image", PROPERTY_IMAGE, NULL, NULL },
	{ "Checked", PROPERTY_BOOL, NULL, "false" },
	{ "Enabled", PROPERTY_BOOL, NULL, "true" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gToolBarButton[] = {
	{ "Icon", PROPERTY_ICON, NULL, NULL },
	{ "Image", PROPERTY_IMAGE, NULL, NULL },
	{ "Hint", PROPERTY_TEXT, NULL, NULL },
	{ "Enabled", PROPERTY_BOOL, NULL, "true" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gStatusBarPanel[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "Width", PROPERTY_NUMBER, NULL, "100" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gListViewColumn[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "Width", PROPERTY_NUMBER, NULL, "0" },
	{ "Right", PROPERTY_BOOL, NULL, "false" },
	{ "Units", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

static const PROPERTYTYPE gTreeListColumn[] = {
	{ "Text", PROPERTY_TEXT, NULL, NULL },
	{ "Width", PROPERTY_NUMBER, NULL, "0" },
	{ "Editable", PROPERTY_BOOL, NULL, "false" },
	LAST_PROPERTY
};

#define NO_PARTS		NULL, NULL, NULL, false, 0
#define MENU_ITEMS		"Items", "MenuItem", true, 0

static const CONTROLTYPE gFormType = { "Form", gForm, "Closed Activated Deactivated", true, true, NO_PARTS };
static const CONTROLTYPE gCustomType = { "", gNone, "", false, true, NO_PARTS };

static const CONTROLTYPE gPartTypes[] = {
	{ "Menu", gMenu, "Opening", false, false, NULL, MENU_ITEMS },
	{ "MenuItem", gMenuItem, "Click", false, false, NULL, MENU_ITEMS },
	{ "ToolBarButton", gToolBarButton, "Click", false, false, NO_PARTS },
	{ "StatusBarPanel", gStatusBarPanel, "", false, false, NO_PARTS },
	{ "ListViewColumn", gListViewColumn, "", false, false, NO_PARTS },
	{ "TreeListColumn", gTreeListColumn, "", false, false, NO_PARTS },
	{ TYPE_SEPARATOR, gNone, "", false, false, NO_PARTS }
};
#define PART_COUNT		(sizeof(gPartTypes) / sizeof(gPartTypes[0]))

static const CONTROLTYPE gTypes[] = {
	{ "Button", gButton, "", false, true, NO_PARTS },
	{ "CheckBox", gCheckBox, "CheckedChanged", false, true, NO_PARTS },
	{ "ColorPicker", gColorPicker, "ColorChanged", false, true, NO_PARTS },
	{ "ComboBox", gComboBox, "SelectedIndexChanged", false, true, NO_PARTS },
	{ "ConsoleView", gNone, "Ended", false, true, NO_PARTS },
	{ "ContextMenu", gNone, "Opening", false, false, NULL, MENU_ITEMS },
	{ "DataGrid", gNone, "SelectedCellChanged CellActivated SortClicked", false, true, NO_PARTS },
	{ "ImageBox", gImageBox, "ZoomChanged", false, true, NO_PARTS },
	{ "Label", gLabel, "", false, true, NO_PARTS },
	{ "LineChart", gLineChart, "", false, true, NO_PARTS },
	{ "ListBox", gListBox, "SelectedIndexChanged ItemActivated", false, true, NO_PARTS },
	{ "ListView", gListView, "SelectedRowChanged RowActivated RowCheckChanged SortClicked ColumnResized", false, true, NULL, "Columns", "ListViewColumn", false, 10 },
	{ "MainMenu", gNone, "", false, true, "Text Location Size Anchor TabStop", "Items", "Menu", false, 12 },
	{ "Panel", gPanel, "", true, true, NO_PARTS },
	{ "Picture", gPicture, "", false, true, NO_PARTS },
	{ "ProgressBar", gProgressBar, "", false, true, NO_PARTS },
	{ "RadioButton", gRadioButton, "CheckedChanged", false, true, NO_PARTS },
	{ "ScrollBar", gScrollBar, "Scroll", false, true, NO_PARTS },
	{ "Slider", gSlider, "Changed Chosen", false, true, NO_PARTS },
	{ "Splitter", gSplitter, "Moved", false, true, NO_PARTS },
	{ "StatusBar", gNone, "", false, true, "Location Size Anchor TabStop", "Panels", "StatusBarPanel", false, 6 },
	{ "TabStrip", gTabStrip, "SelectedIndexChanged CloseClicked", false, true, NO_PARTS },
	{ "TextBox", gTextBox, "", false, true, NO_PARTS },
	{ "TextEditor", gTextEditor, "CursorMoved Changed", false, true, NO_PARTS },
	{ "Timer", gTimer, "Tick", false, false, NO_PARTS },
	{ "ToolBar", gNone, "HintChanged", false, true, "Text TabStop", "Buttons", "ToolBarButton", true, 0 },
	{ "TreeList", gNone, "SelectedRowChanged RowActivated RowToggled CellEdited ButtonClicked", false, true, NULL, "Columns", "TreeListColumn", false, 6 },
	{ "TreeView", gTreeView, "AfterSelect BeforeExpand NodeActivated", false, true, NO_PARTS }
};
#define TYPE_COUNT		(sizeof(gTypes) / sizeof(gTypes[0]))

#define THEME_ENTRY(eName, sName, uColor)	" COLOR_" #eName
static const char gColors[] = "COLOR_PARENT COLOR_DESKTOP" THEME_COLOR_LIST(THEME_ENTRY);
#undef THEME_ENTRY

//What code on a form uses from Form and Control. With such a name, a member would hide it.
static const char gReserved[] = "Activate Activated Add AllowDrop AllowDropFiles Anchor BackColor BorderStyle Bounds CanDock CanFocus CenterToScreen Click"
	" ClickMenu ClientHeight ClientRect ClientWidth Close Closed Contains ContentRect Control Deactivated DialogResult DoDragDrop DoDragFiles Dock DoubleClick"
	" DragButton DragDrop DragEffect DragFileCount DragFiles DragLeave DragModifiers DragOver DragSource DragX DragY Enabled FindForm Focus Focused ForeColor"
	" Form FormState FormX FormY GetContextMenu GotFocus Height Invalidate IsActive IsBusy IsDrawnActive IsMouseOver IsOpen IsPressed IsShown ItemDrag"
	" Left LostFocus Maximize MenuItem Minimize MouseThrough OnClick OnClosed OnClosing OnConsoleChanged OnDescribe OnDesktopChanged OnDoubleClick"
	" OnDragLeave OnDragOver OnFontChanged OnGotFocus OnKeyDown OnLostFocus OnMnemonic OnMouseDown OnMouseEnter OnMouseLeave OnMouseMove OnMouseUp"
	" OnMouseWheel OnPaint OnResize OnScreenSize OnSystemKey OnTextChanged Parent PerformClick Remove Resize Restore SetAcceptButton SetAllowDrop"
	" SetAllowDropFiles SetAnchor SetBackColor SetBorderStyle SetBounds SetCanActivate SetCanClose SetCanMaximize SetCanMinimize SetCancelButton"
	" SetClientSize SetContextMenu SetDialogResult SetDragEffect SetDragText SetEnabled SetForeColor SetLayer SetLocation SetMainMenu SetMinimumSize"
	" SetMouseOwner SetMouseThrough SetShowInTaskbar SetSize SetStatusBar SetTabStop SetTag SetText SetVisible Show ShowDialog ShowsFocus TabStop Tag"
	" TakesKey Text TextChanged ToolBarButton Top TypeName Visible Width";

//The keys of a shortcut, as MenuItem::ShortcutText() has them. Those after the empty one are other names of keys that are there already.
static const struct { const char *sName; const char *sCode; } gKeys[] = {
	{ "Left", "KEY_ARROWLEFT" }, { "Right", "KEY_ARROWRIGHT" }, { "Up", "KEY_ARROWUP" }, { "Down", "KEY_ARROWDOWN" },
	{ "Home", "KEY_HOME" }, { "End", "KEY_END" }, { "PgUp", "KEY_PAGEUP" }, { "PgDn", "KEY_PAGEDOWN" }, { "Del", "KEY_DELETE" }, { "Ins", "KEY_INSERT" },
	{ "Space", "KEY_SPACE" }, { "Enter", "KEY_RETURN" }, { "Backspace", "KEY_BACKSPACE" }, { "Tab", "KEY_TAB" }, { "Break", "KEY_BREAK" },
	{ "[", "KEY_BRACKET_LEFT" }, { "]", "KEY_BRACKET_RIGHT" }, { "-", "KEY_MINUS" }, { "", "" },
	{ "PageUp", "KEY_PAGEUP" }, { "PageDown", "KEY_PAGEDOWN" }, { "Delete", "KEY_DELETE" }, { "Insert", "KEY_INSERT" }, { "Return", "KEY_RETURN" }
};
#define KEY_COUNT		(sizeof(gKeys) / sizeof(gKeys[0]))

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The words of a text, which has one space between them.
static List<String> WordsOf(const char *sText)
{
	List<String> Words;
	while(*sText)
	{
		const int iSpace = IndexOf(sText, ' ');
		const uint uLength = (iSpace >= 0) ? (uint)iSpace : strlen(sText);
		Words.Add(String(sText, uLength));
		sText += uLength + ((iSpace >= 0) ? 1 : 0);
	}
	return Words;
}

static bool HasWord(const char *sText, const char *sWord)
{
	const List<String> Words = WordsOf(sText);
	for(uint uWord = 0; uWord < Words.Count(); uWord++)
	{
		if(Words[uWord].Is(sWord))
		{
			return true;
		}
	}
	return false;
}

uint ControlTypes::Count(void)
{
	return TYPE_COUNT;
}

const CONTROLTYPE *ControlTypes::At(uint uIndex)
{
	return (uIndex < TYPE_COUNT) ? &gTypes[uIndex] : NULL;
}

const CONTROLTYPE *ControlTypes::Find(const char *sName)
{
	for(uint uType = 0; uType < TYPE_COUNT; uType++)
	{
		if(strcmp(gTypes[uType].sName, sName) == 0)
		{
			return &gTypes[uType];
		}
	}
	return NULL;
}

const CONTROLTYPE *ControlTypes::FindPart(const char *sName)
{
	for(uint uType = 0; uType < PART_COUNT; uType++)
	{
		if(strcmp(gPartTypes[uType].sName, sName) == 0)
		{
			return &gPartTypes[uType];
		}
	}
	return NULL;
}

const CONTROLTYPE *ControlTypes::FormType(void)
{
	return &gFormType;
}

const CONTROLTYPE *ControlTypes::CustomType(void)
{
	return &gCustomType;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

List<const PROPERTYTYPE *> ControlTypes::Properties(const CONTROLTYPE *pType)
{
	List<const PROPERTYTYPE *> All;
	for(const PROPERTYTYPE *pProperty = pType->pProperties; pProperty->sName; pProperty++)
	{
		All.Add(pProperty);
	}
	//The place of a form is on the desktop, so its list has all that it needs.
	for(const PROPERTYTYPE *pProperty = gCommon; pProperty->sName && pType->bVisible && pType != &gFormType; pProperty++)
	{
		if(!pType->sWithout || !HasWord(pType->sWithout, pProperty->sName))
		{
			All.Add(pProperty);
		}
	}
	return All;
}

List<String> ControlTypes::Events(const CONTROLTYPE *pType)
{
	List<String> All = WordsOf(pType->sEvents);
	if(pType->bVisible)
	{
		All.Add(WordsOf(COMMON_EVENTS));
	}
	return All;
}

const PROPERTYTYPE *ControlTypes::FindProperty(const CONTROLTYPE *pType, const char *sName)
{
	const List<const PROPERTYTYPE *> All = Properties(pType);
	for(uint uProperty = 0; uProperty < All.Count(); uProperty++)
	{
		if(strcmp(All[uProperty]->sName, sName) == 0)
		{
			return All[uProperty];
		}
	}
	return NULL;
}

bool ControlTypes::HasEvent(const CONTROLTYPE *pType, const char *sName)
{
	return HasWord(pType->sEvents, sName) || (pType->bVisible && HasWord(COMMON_EVENTS, sName));
}

List<String> ControlTypes::OptionNames(const PROPERTYTYPE *pProperty)
{
	const List<String> Words = WordsOf(pProperty->sOptions ? pProperty->sOptions : "");
	List<String> Names;
	for(uint uWord = 0; uWord < Words.Count(); uWord += 2)
	{
		Names.Add(Words[uWord]);
	}
	return Names;
}

String ControlTypes::OptionConstant(const PROPERTYTYPE *pProperty, const char *sName)
{
	const List<String> Words = WordsOf(pProperty->sOptions ? pProperty->sOptions : "");
	for(uint uWord = 0; uWord + 1 < Words.Count(); uWord += 2)
	{
		if(Words[uWord].Is(sName))
		{
			return Words[uWord + 1];
		}
	}
	return String();
}

bool ControlTypes::IsColorName(const char *sName)
{
	return HasWord(gColors, sName);
}

//The code of a key, empty if there is no such key. *pName is how it is written.
static String KeyCode(const String &Key, String *pName)
{
	const char cFirst = ToUpper(Key.Text()[0]);
	const bool bLetter = cFirst >= 'A' && cFirst <= 'Z';
	const bool bDigit = cFirst >= '0' && cFirst <= '9';
	if(Key.Length() == 1 && (bLetter || bDigit))
	{
		*pName = String(&cFirst, 1);
		return String("KEY_") + *pName;
	}
	const int iNumber = atoi(Key.Text() + (cFirst == 'F' ? 1 : 0));
	char sNumber[16];
	snprintf(sNumber, sizeof(sNumber), "F%d", iNumber);
	if(iNumber >= 1 && iNumber <= 12 && Key.IsSameName(sNumber))
	{
		*pName = sNumber;
		return String("KEY_") + sNumber;
	}
	for(uint uKey = 0; uKey < KEY_COUNT && !Key.IsEmpty(); uKey++)
	{
		if(!Key.IsSameName(gKeys[uKey].sName))
		{
			continue;
		}
		uint uFirst = 0;		//The one with the same code has the name that is displayed.
		while(strcmp(gKeys[uFirst].sCode, gKeys[uKey].sCode) != 0)
		{
			uFirst++;
		}
		*pName = gKeys[uFirst].sName;
		return gKeys[uKey].sCode;
	}
	return String();
}

bool ControlTypes::ReadShortcut(const String &Text, String *pName, String *pCode)
{
	static const struct { const char *sName; const char *sCode; } gModifiers[] = { { "Ctrl", "KEYMOD_CTRL" }, { "Alt", "KEYMOD_ALT" }, { "Shift", "KEYMOD_SHIFT" } };
	bool bHas[3] = { false, false, false };
	String Part;
	String Key;
	for(const char *sText = Text.Text(); ; sText++)
	{
		if(*sText && *sText != '+')
		{
			Part += (*sText != ' ') ? String(sText, 1) : String();
			continue;
		}
		if(!*sText)
		{
			Key = Part;
			break;
		}
		int iModifier = 0;
		while(iModifier < 3 && !Part.IsSameName(gModifiers[iModifier].sName))
		{
			iModifier++;
		}
		if(iModifier == 3)
		{
			return false;
		}
		bHas[iModifier] = true;
		Part = String();
	}
	String Name;
	const String Code = KeyCode(Key, &Name);
	//One that types something needs Ctrl or Alt: otherwise nobody could type it any more.
	const bool bTypes = Name.Length() == 1 || Name.Is("Space") || Name.Is("Enter") || Name.Is("Backspace") || Name.Is("Tab");
	if(Code.IsEmpty() || (bTypes && !bHas[0] && !bHas[1]))
	{
		return false;
	}
	*pName = String();
	String Modifiers;
	for(int iModifier = 0; iModifier < 3; iModifier++)
	{
		if(bHas[iModifier])
		{
			*pName += String(gModifiers[iModifier].sName) + "+";
			Modifiers += String(Modifiers.IsEmpty() ? "" : " | ") + gModifiers[iModifier].sCode;
		}
	}
	*pName += Name;
	*pCode = Code + ", " + (Modifiers.IsEmpty() ? String("0") : Modifiers);
	return true;
}

bool ControlTypes::IsReserved(const char *sName)
{
	return HasWord(gReserved, sName);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
