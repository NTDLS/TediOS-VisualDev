////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROPERTYPANE_CPP_
#define _VISUALDEV_PROPERTYPANE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    PropertyPane, see PropertyPane.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/FormFiles/CodeFile.h"
#include "DesignControls.h"
#include "FormDesigner.h"
#include "ColorForm.h"
#include "IconForm.h"
#include "LinesForm.h"
#include "ShortcutForm.h"
#include "PropertyPane.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define NAME_ROW		"(Name)"
#define NAME_WIDTH		116
#define TAB_EVENTS		1

static bool IsPlace(const String &Name)
{
	return Name.Is("Location") || Name.Is("Size") || Name.Is("ClientSize");
}

PropertyPane::PropertyPane(FormDesigner *pOwner)
{
	this->pOwner = pOwner;
	this->uChoiceRow = 0;
	this->bFilling = false;
	this->Objects.SelectedIndexChanged.Add(this, &PropertyPane::OnObject);
	this->Add(&this->Objects);
	(void)this->Kinds.Add("Properties");
	(void)this->Kinds.Add("Events");
	this->Kinds.SelectedIndexChanged.Add(this, &PropertyPane::OnKind);
	this->Add(&this->Kinds);
	this->Values.AddColumn("Name", NAME_WIDTH);
	this->Values.AddColumn("Value", 0);
	this->Values.SetEditable(1, true);
	this->Values.CellEdited.Add(this, &PropertyPane::OnEdited);
	this->Values.ButtonClicked.Add(this, &PropertyPane::OnButton);
	this->Add(&this->Values);
}

void PropertyPane::OnResize(void)
{
	Control::OnResize();
	const int iTop = this->Objects.Height() + 4;
	this->Objects.SetBounds(0, 0, this->iWidth, this->Objects.Height());
	this->Kinds.SetBounds(0, iTop, this->iWidth, TABSTRIP_HEIGHT);
	this->Values.SetBounds(0, iTop + TABSTRIP_HEIGHT, this->iWidth, this->iHeight - iTop - TABSTRIP_HEIGHT);
}

void PropertyPane::EditValues(void)
{
	(void)this->Values.Focus();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//What it displays.

void PropertyPane::FillObjects(void)
{
	const FormFile *pFile = this->pOwner->File();
	List<String> Names;
	Names.Add(String());
	Names.Add(pFile->Names());
	List<String> Texts;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		const FormItem *pItem = uName ? pFile->Find(Names[uName].Text()) : NULL;
		Texts.Add(uName ? Names[uName] + "  " + pItem->Type : pFile->ClassName() + "  Form");
	}
	//Only when it is another list: it can be open.
	bool bSame = (int)Texts.Count() == this->Objects.Count();
	for(uint uText = 0; uText < Texts.Count() && bSame; uText++)
	{
		bSame = Texts[uText].Is(this->Objects.ItemText(uText));
	}
	if(!bSame)
	{
		this->Objects.Clear();
		for(uint uText = 0; uText < Texts.Count(); uText++)
		{
			(void)this->Objects.Add(Texts[uText].Text());
		}
	}
	this->ObjectNames = Names;
	const List<String> &Selected = this->pOwner->Selection();
	int iSelected = Selected.Count() ? -1 : 0;
	for(uint uName = 1; uName < Names.Count() && Selected.Count() == 1; uName++)
	{
		iSelected = Names[uName].Is(Selected[0].Text()) ? (int)uName : iSelected;
	}
	this->Objects.SetSelectedIndex(iSelected);
}

List<PropertyPane::PROPERTYROW> PropertyPane::RowsOf(void)
{
	List<PROPERTYROW> New;
	const List<FormItem *> Items = this->pOwner->SelectedItems();
	const CONTROLTYPE *pFirst = FormFile::TypeOf(*Items[0]);
	if(this->Kinds.SelectedIndex() == TAB_EVENTS)
	{
		const List<String> Events = ControlTypes::Events(pFirst);
		for(uint uEvent = 0; uEvent < Events.Count(); uEvent++)
		{
			PROPERTYROW Row;
			Row.Name = Events[uEvent];
			Row.pType = NULL;
			New.Add(Row);
		}
	}
	else{
		if(Items.Count() == 1 && this->pOwner->Selection().Count())
		{
			PROPERTYROW Row;
			Row.Name = NAME_ROW;
			Row.pType = NULL;
			New.Add(Row);
		}
		const List<const PROPERTYTYPE *> Properties = ControlTypes::Properties(pFirst);
		for(uint uProperty = 0; uProperty < Properties.Count(); uProperty++)
		{
			PROPERTYROW Row;
			Row.Name = Properties[uProperty]->sName;
			Row.pType = Properties[uProperty];
			New.Add(Row);
		}
	}
	for(uint uRow = New.Count(); uRow > 0; uRow--)
	{
		bool bAll = Items.Count() == 1 || !New[uRow - 1].Name.Is("Location"); //Not all at the same place.
		for(uint uItem = 1; uItem < Items.Count() && bAll; uItem++)
		{
			const CONTROLTYPE *pType = FormFile::TypeOf(*Items[uItem]);
			const PROPERTYTYPE *pOther = ControlTypes::FindProperty(pType, New[uRow - 1].Name.Text());
			bAll = New[uRow - 1].pType ? (pOther && pOther->eKind == New[uRow - 1].pType->eKind) : ControlTypes::HasEvent(pType, New[uRow - 1].Name.Text());
		}
		if(!bAll)
		{
			New.Remove(uRow - 1);
		}
	}
	return New;
}

//In one line.
static String CellText(const String &Value, const PROPERTYTYPE *pType)
{
	String Out;
	for(const char *sText = Value.Text(); *sText; sText++)
	{
		Out += (*sText != '\n') ? String(sText, 1) : String((pType && pType->eKind == PROPERTY_LINES) ? ", " : " ");
	}
	return Out;
}

void PropertyPane::Fill(void)
{
	this->bFilling = true;
	this->FillObjects();
	const List<PROPERTYROW> New = this->RowsOf();
	bool bSame = New.Count() == this->Rows.Count();
	for(uint uRow = 0; uRow < New.Count() && bSame; uRow++)
	{
		bSame = New[uRow].pType == this->Rows[uRow].pType && New[uRow].Name.Is(this->Rows[uRow].Name.Text());
	}
	if(!bSame)
	{
		//The same property as before stays selected, like the text of one button after another.
		const int iOld = this->Values.SelectedRow();
		const String Old = (iOld >= 0 && iOld < (int)this->Rows.Count()) ? this->Rows[iOld].Name : String();
		this->Rows = New;
		this->Values.Clear();
		int iSelect = 0;
		for(uint uRow = 0; uRow < New.Count(); uRow++)
		{
			const int iRow = this->Values.InsertRow(uRow, 0, NULL);
			this->Values.SetCell(iRow, 0, New[uRow].Name.Text());
			iSelect = New[uRow].Name.Is(Old.Text()) ? iRow : iSelect;
		}
		this->Values.SetSelectedRow(iSelect);
	}

	const List<FormItem *> Items = this->pOwner->SelectedItems();
	const FormItem *pMain = Items[Items.Count() - 1];
	const Rect rBounds = this->pOwner->MainBounds();
	for(uint uRow = 0; uRow < New.Count(); uRow++)
	{
		const PROPERTYTYPE *pType = New[uRow].pType;
		String Value = pMain->Value(New[uRow].Name.Text());
		bool bDim = false;
		bool bWrong = false;
		TREELISTBUTTON eButton = TREELISTBUTTON_ARROW;
		if(New[uRow].Name.Is(NAME_ROW))
		{
			Value = pMain->Name;
			eButton = TREELISTBUTTON_NONE;
		}
		else if(pType)
		{
			String Ignored;
			bDim = Value.IsEmpty();
			bWrong = !bDim && !FormFile::CheckValue(pType, Value, &Ignored);
			if(bDim && IsPlace(New[uRow].Name))
			{
				char sPair[32];
				const bool bPlace = New[uRow].Name.Is("Location");
				snprintf(sPair, sizeof(sPair), "%d, %d", bPlace ? rBounds.iX : rBounds.iWidth, bPlace ? rBounds.iY : rBounds.iHeight);
				Value = sPair;
			}
			else if(bDim)
			{
				Value = DesignControls::Default(*pMain, pType);
			}
			switch(pType->eKind)
			{
				case PROPERTY_NUMBER:
				case PROPERTY_PAIR:
				case PROPERTY_CHARACTER:	eButton = TREELISTBUTTON_NONE;	break;
				case PROPERTY_TEXT:
					//Typing in one line would lose the others.
					eButton = (IndexOf(Value.Text(), '\n') >= 0) ? TREELISTBUTTON_ONLY : TREELISTBUTTON_MORE;
					break;
				case PROPERTY_ICON:
				case PROPERTY_SHORTCUT:
				case PROPERTY_COLOR:		eButton = TREELISTBUTTON_MORE;	break;
				case PROPERTY_LINES:		eButton = TREELISTBUTTON_ONLY;	break;
				default:					break;
			}
		}
		this->Values.SetCell(uRow, 1, CellText(Value, pType).Text());
		this->Values.SetDim(uRow, 1, bDim);
		this->Values.SetMarked(uRow, bWrong ? 1 : -1);
		this->Values.SetButton(uRow, 1, eButton);
	}
	this->bFilling = false;
}

void PropertyPane::OnObject(Component *pSender)
{
	const int iObject = this->Objects.SelectedIndex();
	if(!this->bFilling && iObject >= 0 && iObject < (int)this->ObjectNames.Count())
	{
		this->pOwner->Select(this->ObjectNames[iObject]);
	}
}

void PropertyPane::OnKind(Component *pSender)
{
	this->Fill();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Changing it.

//What the user can also type: "20 60" and "[20, 60]" are "20, 60", "#E0E0E0" is 0xE0E0E0, and "ctrl+s" is Ctrl+S.
static String Normal(const String &Text, const PROPERTYTYPE *pType)
{
	const char *sText = Text.Text();
	if(pType->eKind == PROPERTY_SHORTCUT)
	{
		String Name;
		String Ignored;
		return ControlTypes::ReadShortcut(Text, &Name, &Ignored) ? Name : Text;
	}
	if(pType->eKind == PROPERTY_COLOR)
	{
		return (sText[0] == '#') ? String("0x") + (sText + 1) : Text;
	}
	if(pType->eKind != PROPERTY_PAIR && pType->eKind != PROPERTY_FLAGS)
	{
		return Text;
	}
	String Out;
	for(; *sText; sText++)
	{
		const bool bBetween = *sText == ' ' || *sText == ',' || *sText == '[' || *sText == ']' || *sText == ';';
		if(!bBetween)
		{
			Out += (Out.Last() == ',') ? " " : "";
			Out += *sText;
		}
		else if(!Out.IsEmpty() && Out.Last() != ',')
		{
			Out += ",";
		}
	}
	return (Out.Last() == ',') ? Out.Start(Out.Length() - 1) : Out;
}

void PropertyPane::Apply(uint uRow, const String &Value)
{
	const PROPERTYROW Row = this->Rows[uRow]; //A copy: the rows can be other ones after it.
	String Why;
	if(Row.Name.Is(NAME_ROW))
	{
		if(!this->pOwner->Rename(Value, &Why))
		{
			this->pOwner->Warn(Why);
		}
		return;
	}
	const String New = Row.pType ? Normal(Value, Row.pType) : Value;
	const bool bOK = New.IsEmpty() || (Row.pType ? FormFile::CheckValue(Row.pType, New, &Why) : this->pOwner->File()->CheckHandler(New, Row.Name, &Why));
	if(bOK)
	{
		this->pOwner->SetProperty(Row.Name, New);
	}
	else{
		this->pOwner->Warn(Why);
	}
}

void PropertyPane::OnEdited(Component *pSender)
{
	this->Apply(this->Values.EditedRow(), String(this->Values.EditedText()));
}

void PropertyPane::AddChoice(const char *sText, const String &Value, bool bChecked)
{
	MenuItem *pItem = this->Choices.Add(sText, this, &PropertyPane::OnChoice);
	pItem->SetTag((void *)(size_t)this->ChoiceValues.Count());
	pItem->SetChecked(bChecked);
	this->ChoiceValues.Add(Value);
}

void PropertyPane::OnChoice(Component *pSender)
{
	const uint uChoice = (uint)(size_t)((MenuItem *)pSender)->Tag();
	const String Value = this->ChoiceValues[uChoice];
	const PROPERTYROW Row = this->Rows[this->uChoiceRow];
	if(!Row.pType && uChoice == 0)
	{
		this->pOwner->OpenHandler(Row.Name); //The new function, or the one that is there.
		return;
	}
	this->Apply(this->uChoiceRow, Value);
}

void PropertyPane::OnButton(Component *pSender)
{
	const uint uRow = this->Values.ButtonRow();
	const PROPERTYTYPE *pType = this->Rows[uRow].pType;
	const List<FormItem *> Items = this->pOwner->SelectedItems();
	const FormItem *pMain = Items[Items.Count() - 1];
	const String Now = pMain->Value(this->Rows[uRow].Name.Text());
	if(pType && (pType->eKind == PROPERTY_TEXT || pType->eKind == PROPERTY_LINES))
	{
		LinesForm Dialog(pType->sName, (pType->eKind == PROPERTY_LINES) ? "One in each line:" : "Text:", Now);
		if(Dialog.ShowDialog(this->FindForm()) == DIALOG_OK)
		{
			this->Apply(uRow, Dialog.Entered());
		}
		return;
	}
	if(pType && pType->eKind == PROPERTY_COLOR)
	{
		ColorForm Dialog(pType->sName, Now);
		if(Dialog.ShowDialog(this->FindForm()) == DIALOG_OK)
		{
			this->Apply(uRow, Dialog.Value());
		}
		return;
	}

	if(pType && pType->eKind == PROPERTY_ICON)
	{
		IconForm Dialog(this->pOwner->Directory(), Now);
		if(Dialog.ShowDialog(this->FindForm()) == DIALOG_OK)
		{
			this->Apply(uRow, Dialog.Chosen());
		}
		return;
	}
	if(pType && pType->eKind == PROPERTY_SHORTCUT)
	{
		ShortcutForm Dialog(Now);
		if(Dialog.ShowDialog(this->FindForm()) == DIALOG_OK)
		{
			this->Apply(uRow, Dialog.Entered());
		}
		return;
	}

	this->uChoiceRow = uRow;
	this->Choices.Clear();
	this->ChoiceValues.Clear();
	if(!pType)
	{
		this->AddChoice((String(Now.IsEmpty() ? "New function " : "Go to ") + this->pOwner->HandlerFor(this->Rows[uRow].Name)).Text(), String(), false);
		this->Choices.AddSeparator();
		const List<String> Handlers = this->pOwner->Handlers();
		for(uint uHandler = 0; uHandler < Handlers.Count(); uHandler++)
		{
			this->AddChoice(Handlers[uHandler].Text(), Handlers[uHandler], Handlers[uHandler].Is(Now.Text()));
		}
		this->AddChoice("None", String(), Now.IsEmpty());
	}
	else{
		const String Default = DesignControls::Default(*pMain, pType);
		List<String> All = ControlTypes::OptionNames(pType);
		if(pType->eKind == PROPERTY_IMAGE)
		{
			All = this->pOwner->ImageNames();
		}
		else if(pType->eKind == PROPERTY_CONTROL)
		{
			All = this->pOwner->NamesOf(pType->sOptions);
		}
		else if(!All.Count())
		{
			All.Add(String("true"));
			All.Add(String("false"));
		}
		const List<String> Parts = FormFile::PartsOf(Now.IsEmpty() ? Default : Now, pType->eKind);
		for(uint uOption = 0; uOption < All.Count(); uOption++)
		{
			List<String> Left;			//Of flags: what is there after a click on this one.
			bool bHas = false;
			for(uint uPart = 0; uPart < Parts.Count(); uPart++)
			{
				const bool bThis = Parts[uPart].Is(All[uOption].Text());
				bHas = bHas || bThis;
				if(!bThis && !Parts[uPart].IsEmpty())
				{
					Left.Add(Parts[uPart]);
				}
			}
			if(!bHas)
			{
				Left.Add(All[uOption]);
			}
			this->AddChoice(All[uOption].Text(), (pType->eKind == PROPERTY_FLAGS) ? FormFile::Joined(Left, ", ") : All[uOption], bHas);
		}
		if(All.Count())
		{
			this->Choices.AddSeparator();
		}
		this->AddChoice(Default.IsEmpty() ? "None" : "Default", String(), Now.IsEmpty());
	}
	const Rect rCell = this->Values.CellArea(uRow, 1);
	this->Choices.Show(&this->Values, rCell.iX, rCell.Bottom());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
