////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNCONTROLS_CPP_
#define _VISUALDEV_DESIGNCONTROLS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignControls, see DesignControls.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "DesignControls.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//A control of the application: only its place can be displayed.
class DesignBox : public Control {
public:
	virtual const char *TypeName(void) { return "DesignBox"; }
	DesignBox(const FormItem &Item)
	{
		this->Title = Item.Type;
		this->iWidth = 120;
		this->iHeight = 60;
	}

protected:
	virtual void OnPaint(Painter *pPainter)
	{
		Control::OnPaint(pPainter);
		pPainter->DrawRect(0, 0, this->iWidth, this->iHeight, COLOR_BORDER);
		pPainter->DrawLine(0, 0, this->iWidth - 1, this->iHeight - 1, COLOR_LINE);
		pPainter->DrawLine(0, this->iHeight - 1, this->iWidth - 1, 0, COLOR_LINE);
		pPainter->DrawTextAligned(Rect(4, (this->iHeight - Painter::LineHeight()) / 2, this->iWidth - 8, Painter::LineHeight()), this->Title.Text(),
			this->ForeColor(), TEXTALIGN_CENTER);
	}

private:
	String Title;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define THEME_ENTRY(eName, sName, uColor)	{ "COLOR_" #eName, COLOR_##eName },
static const struct { const char *sName; uint uColor; } gColorNames[] = { THEME_COLOR_LIST(THEME_ENTRY) { "COLOR_DESKTOP", COLOR_DESKTOP } };
#undef THEME_ENTRY
#define COLOR_NAMES		(sizeof(gColorNames) / sizeof(gColorNames[0]))

uint DesignControls::ColorOf(const String &Value)
{
	const char *sText = Value.Text();
	for(uint uName = 0; uName < COLOR_NAMES; uName++)
	{
		if(Value.Is(gColorNames[uName].sName))
		{
			return gColorNames[uName].uColor;
		}
	}
	if(sText[0] != '0' || sText[1] != 'x')
	{
		return COLOR_PARENT;
	}
	uint uColor = 0;
	for(sText += 2; *sText; sText++)
	{
		const char cDigit = ToUpper(*sText);
		uColor = uColor * 16 + ((cDigit >= 'A') ? cDigit - 'A' + 10 : cDigit - '0');
	}
	return uColor;
}

List<String> DesignControls::ColorNames(void)
{
	List<String> Names;
	for(uint uName = 0; uName < COLOR_NAMES; uName++)
	{
		Names.Add(String(gColorNames[uName].sName));
	}
	return Names;
}

int DesignControls::Number(const String &Value, uint uPart)
{
	const List<String> Parts = FormFile::PartsOf(Value, PROPERTY_PAIR);
	return (uPart < Parts.Count()) ? atoi(Parts[uPart].Text()) : 0;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Control *DesignControls::Create(const FormItem &Item)
{
	const String &Type = Item.Type;
	const bool bVertical = !Item.Value("Vertical").Is("false");
	if(!FormFile::TypeOf(Item)->bVisible)
	{
		return NULL;
	}
#define CREATE(TControl)	if(Type.Is(#TControl)) { return new TControl(); }
	CREATE(ToolButton)
	CREATE(Button)
	CREATE(CheckBox)
	CREATE(ColorPicker)
	CREATE(ComboBox)
	CREATE(ConsoleView)
	CREATE(DataGrid)
	CREATE(ImageBox)
	CREATE(Label)
	CREATE(LineChart)
	CREATE(LinkLabel)
	CREATE(ListBox)
	CREATE(ListView)
	CREATE(MainMenu)
	CREATE(Panel)
	CREATE(PathBar)
	CREATE(Picture)
	CREATE(ProgressBar)
	CREATE(RadioButton)
	CREATE(Slider)
	CREATE(StatusBar)
	CREATE(TabStrip)
	CREATE(TextBox)
	CREATE(TextEditor)
	CREATE(ToolBar)
	CREATE(TreeList)
	CREATE(TreeView)
#undef CREATE
	if(Type.Is("AnimationView"))
	{
		AnimationView *pView = new AnimationView();
		pView->SetRunning(false); //The designer displays the first frame.
		return pView;
	}
	if(Type.Is("ScrollBar"))
	{
		return new ScrollBar(bVertical);
	}
	if(Type.Is("Splitter"))
	{
		return new Splitter(bVertical);
	}
	return new DesignBox(Item);
}

//Which one of the options it is: the tables below have the constants in the same order.
static uint OptionOf(const PROPERTYTYPE *pType, const String &Value)
{
	const List<String> Names = ControlTypes::OptionNames(pType);
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		if(Names[uName].Is(Value.Text()))
		{
			return uName;
		}
	}
	return 0;
}

//What all controls have. False if it is not one of these.
static bool SetCommon(Control *pControl, const String &Name, const String &Value)
{
	const int iFirst = DesignControls::Number(Value, 0);
	const int iSecond = DesignControls::Number(Value, 1);
	if(Name.Is("Text"))
	{
		pControl->SetText(Value.Text());
	}
	else if(Name.Is("Location"))
	{
		pControl->SetLocation(iFirst, iSecond);
	}
	else if(Name.Is("Size"))
	{
		pControl->SetSize(iFirst, iSecond);
	}
	else if(Name.Is("Anchor"))
	{
		static const char * const gSides[] = { "Left", "Top", "Right", "Bottom" };
		static const uint gAnchors[] = { ANCHOR_LEFT, ANCHOR_TOP, ANCHOR_RIGHT, ANCHOR_BOTTOM };
		const List<String> Parts = FormFile::PartsOf(Value, PROPERTY_FLAGS);
		uint uAnchor = 0;
		for(uint uPart = 0; uPart < Parts.Count() * 4; uPart++)
		{
			uAnchor |= Parts[uPart / 4].Is(gSides[uPart % 4]) ? gAnchors[uPart % 4] : 0;
		}
		pControl->SetAnchor(uAnchor);
	}
	else if(Name.Is("BackColor"))
	{
		pControl->SetBackColor(DesignControls::ColorOf(Value));
	}
	else if(Name.Is("ForeColor"))
	{
		pControl->SetForeColor(DesignControls::ColorOf(Value));
	}
	else if(Name.Is("Enabled"))
	{
		pControl->SetEnabled(Value.Is("true"));
	}
	else{
		return Name.Is("Visible") || Name.Is("TabStop") || Name.Is("AllowDrop") || Name.Is("AllowDropFiles"); //Not to be seen here.
	}
	return true;
}

template <class TControl> static void AddLines(TControl *pControl, const String &Value)
{
	const List<String> Lines = FormFile::PartsOf(Value, PROPERTY_LINES);
	for(uint uLine = 0; uLine < Lines.Count(); uLine++)
	{
		(void)pControl->Add(Lines[uLine].Text());
	}
}

void DesignControls::Set(Control *pControl, const FormItem &Item, const PROPERTYTYPE *pType, const String &Value, Image *pImage)
{
	const String Name(pType->sName);
	String Ignored;
	if(Value.IsEmpty() || !FormFile::CheckValue(pType, Value, &Ignored) || SetCommon(pControl, Name, Value))
	{
		return;
	}
	const String &Type = Item.Type;
	const bool bOn = Value.Is("true");
	const int iFirst = Number(Value, 0);
	const int iSecond = Number(Value, 1);
	const uint uOption = OptionOf(pType, Value);
//The function that the property is named after, if the control has this type.
#define SET(TControl, SetFunction, Argument)	if(Type.Is(#TControl) && Name.Is(#SetFunction)) { ((TControl *)pControl)->Set##SetFunction(Argument); return; }
#define SET_PAIR(TControl, SetFunction)	if(Type.Is(#TControl) && Name.Is(#SetFunction)) { ((TControl *)pControl)->Set##SetFunction(iFirst, iSecond); return; }
#define SET_LINES(TControl)	if(Type.Is(#TControl) && Name.Is("Items")) { AddLines((TControl *)pControl, Value); return; }
	static const uint gAligns[] = { TEXTALIGN_LEFT, TEXTALIGN_CENTER, TEXTALIGN_RIGHT };
	static const uint gBorders[] = { PANELBORDER_NONE, PANELBORDER_LINE, PANELBORDER_GROUP };
	static const uint gModes[] = { PICTURE_NORMAL, PICTURE_CENTER, PICTURE_STRETCH, PICTURE_ZOOM, PICTURE_AUTOSIZE };
	if(pType->eKind == PROPERTY_ICON && Type.Is("Button"))
	{
		((Button *)pControl)->SetImage(pImage);
		return;
	}
	if(Type.Is("ToolButton") && (Name.Is("Icon") || Name.Is("Image")))
	{
		((ToolButton *)pControl)->SetImage(pImage);
		return;
	}
	if(Type.Is("ToolButton") && (Name.Is("DisabledIcon") || Name.Is("DisabledImage")))
	{
		((ToolButton *)pControl)->SetDisabledImage(pImage);
		return;
	}
	SET(ToolButton, FaceSize, iFirst)
	if(Type.Is("AnimationView") && (Name.Is("Icon") || Name.Is("Image")))
	{
		((AnimationView *)pControl)->SetImage(pImage);
		return;
	}
	SET(AnimationView, FrameWidth, iFirst)
	SET(Button, Image, pImage)
	SET(CheckBox, AutoSize, bOn)
	SET(CheckBox, Checked, bOn)
	SET(ColorPicker, Color, Theme::Color(ColorOf(Value)))
	SET(ComboBox, Editable, bOn)
	SET_LINES(ComboBox)
	SET(ComboBox, SelectedIndex, iFirst)
	SET(ImageBox, Image, pImage)
	SET(Label, AutoSize, bOn)
	SET(Label, TextAlign, gAligns[uOption])
	SET(LineChart, ValueText, Value.Text())
	SET(LinkLabel, Address, Value.Text())
	SET(LinkLabel, AutoSize, bOn)
	SET(LinkLabel, TextAlign, gAligns[uOption])
	SET(ListBox, Border, bOn)
	SET(ListBox, AlignUnits, bOn)
	SET(ListBox, MultiSelect, bOn)
	SET_LINES(ListBox)
	SET(ListBox, SelectedIndex, iFirst)
	SET(ListView, CheckBoxes, bOn)
	SET(ListView, MultiSelect, bOn)
	SET(ListView, ScrollAcross, bOn)
	SET(ListView, ColumnReorder, bOn)
	SET(ListView, GridLines, bOn)
	SET(ListView, FullRowSelect, bOn)
	SET(Panel, BorderStyle, gBorders[uOption])
	SET(Picture, SizeMode, gModes[uOption])
	SET(Picture, Border, bOn)
	SET(Picture, Image, pImage)
	SET_PAIR(ProgressBar, Range)
	SET(ProgressBar, Value, iFirst)
	SET(ProgressBar, ShowText, bOn)
	SET(RadioButton, AutoSize, bOn)
	SET(RadioButton, Checked, bOn)
	SET_PAIR(ScrollBar, Range)
	SET(ScrollBar, SmallChange, iFirst)
	SET(ScrollBar, Value, iFirst)
	SET_PAIR(Slider, Range)
	SET_PAIR(Slider, Steps)
	SET(Slider, Value, iFirst)
	SET_PAIR(Splitter, Limits)
	SET(TabStrip, CloseButtons, bOn)
	SET_LINES(TabStrip)
	SET(TabStrip, SelectedIndex, iFirst)
	SET(TextBox, MaxLength, iFirst)
	SET(TextBox, PasswordChar, Value.Text()[0])
	SET(TextBox, Placeholder, Value.Text())
	SET(TextBox, ReadOnly, bOn)
	SET(TextEditor, LineNumbers, bOn)
	SET(TextEditor, ReadOnly, bOn)
	SET(TreeView, MultiSelect, bOn)
	SET(TreeView, ShowLines, bOn)
#undef SET
#undef SET_PAIR
#undef SET_LINES
}

void DesignControls::AddParts(Control *pControl, const FormItem &Item, const List<const Image *> &Images)
{
	for(uint uPart = 0; uPart < Item.Children.Count(); uPart++)
	{
		const FormItem &Part = Item.Children[uPart];
		const String Text = Part.Value("Text");
		const String Width = Part.Value("Width");
		const int iWidth = Number(Width);
		if(Item.Type.Is("MainMenu"))
		{
			(void)((MainMenu *)pControl)->Add(Text.Text());
		}
		else if(Item.Type.Is("ToolBar"))
		{
			ToolBar *pBar = (ToolBar *)pControl;
			if(Part.Type.Is(TYPE_SEPARATOR))
			{
				pBar->AddSeparator();
			}
			else{
				//An invisible one stays, to be chosen in the designer.
				ToolBarButton *pButton = pBar->Add(Images[uPart], "");
				pButton->SetText(Text.Text());
				pButton->SetDropDown(Part.Value("DropDown").Is("true"));
				pButton->SetEnabled(!Part.Value("Enabled").Is("false"));
			}
		}
		else if(Item.Type.Is("StatusBar"))
		{
			StatusBar *pBar = (StatusBar *)pControl;
			pBar->SetPanelText(pBar->AddPanel(Width.IsEmpty() ? 100 : iWidth), Text.Text());
		}
		else if(Item.Type.Is("ListView"))
		{
			(void)((ListView *)pControl)->AddColumn(Text.Text(), iWidth, Part.Value("Right").Is("true"));
		}
		else if(Item.Type.Is("TreeList"))
		{
			(void)((TreeList *)pControl)->AddColumn(Text.Text(), iWidth);
		}
	}
}

String DesignControls::Default(const FormItem &Item, const PROPERTYTYPE *pType)
{
	if(pType->sDefault || strcmp(pType->sName, "TabStop") != 0)
	{
		return pType->sDefault ? pType->sDefault : "";
	}
	Control *pNew = Create(Item);
	const bool bStop = pNew && pNew->TabStop();
	delete pNew;
	return bStop ? "true" : "false";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
