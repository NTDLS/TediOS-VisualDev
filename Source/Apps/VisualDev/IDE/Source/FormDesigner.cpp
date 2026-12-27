////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FORMDESIGNER_CPP_
#define _VISUALDEV_FORMDESIGNER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FormDesigner, see FormDesigner.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "../../Project/ResourceFile.h"
#include "DesignControls.h"
#include "PropertyForms.h"
#include "FormDesigner.h"
#include "TOSVersion.H"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define TOOL_POINTER		"Pointer"
#define TOOL_OWN			"Your own..."
#define TOOL_WIDTH			112
#define PANE_WIDTH			250
#define MIN_WIDTH			80			//Of each part.
#define DEFAULT_WIDTH		120			//Of a control that has no size by itself, like an ImageBox.
#define DEFAULT_HEIGHT		80
#define SCROLL_STEP			32
#define PASTE_STEP			8			//Next to the one that was copied.
#define CLIP_START			"Controls:"	//A copy is the yaml of the controls: it can be pasted in a text too.

FormDesigner::FormDesigner(CodeEditor *pEditor) : ToolBar(true), Surface(this), VBar(true), HBar(false), PaneBar(true), Pane(this)
{
	this->pEditor = pEditor;
	this->iToolWidth = TOOL_WIDTH;
	this->iPaneWidth = PANE_WIDTH;
	(void)this->Tools.Add(TOOL_POINTER);
	for(uint uType = 0; uType < ControlTypes::Count(); uType++)
	{
		(void)this->Tools.Add(ControlTypes::At(uType)->sName);
	}
	(void)this->Tools.Add(TOOL_OWN);
	this->Tools.SetSelectedIndex(0);
	this->Tools.SetTabStop(false);
	this->Tools.SelectedIndexChanged.Add(this, &FormDesigner::OnTool);
	this->Tools.ItemActivated.Add(this, &FormDesigner::OnToolActivated);
	this->Tools.ItemDrag.Add(this, &FormDesigner::OnToolDrag);
	this->Add(&this->Tools);
	this->ToolBar.Moved.Add(this, &FormDesigner::OnBar);
	this->Add(&this->ToolBar);
	this->AddMenu();
	this->Surface.SetContextMenu(&this->Menu);
	this->Add(&this->Surface);
	this->VBar.SetSmallChange(SCROLL_STEP);
	this->VBar.Scroll.Add(this, &FormDesigner::OnScroll);
	this->Add(&this->VBar);
	this->HBar.SetSmallChange(SCROLL_STEP);
	this->HBar.Scroll.Add(this, &FormDesigner::OnScroll);
	this->Add(&this->HBar);
	this->PaneBar.Moved.Add(this, &FormDesigner::OnBar);
	this->Add(&this->PaneBar);
	this->Add(&this->Pane);
}

FormDesigner::~FormDesigner(void)
{
	for(uint uImage = 0; uImage < this->Images.Count(); uImage++)
	{
		delete this->Images[uImage].pImage;
	}
}

void FormDesigner::AddMenu(void)
{
	static const struct { const char *sText; DESIGNCOMMAND eCommand; } gAlign[] = { { "&Left", COMMAND_LEFT }, { "&Right", COMMAND_RIGHT },
		{ "&Top", COMMAND_TOP }, { "&Bottom", COMMAND_BOTTOM } };
	static const struct { const char *sText; DESIGNCOMMAND eCommand; } gSizes[] = { { "&Width", COMMAND_WIDTH }, { "&Height", COMMAND_HEIGHT },
		{ "&Both", COMMAND_SIZE } };
	static const struct { const char *sText; DESIGNCOMMAND eCommand; } gPlaces[] = { { "Center &horizontally", COMMAND_CENTER_X },
		{ "Center &vertically", COMMAND_CENTER_Y }, { "Same space &across", COMMAND_SPACE_X }, { "Same space &down", COMMAND_SPACE_Y } };
#define ADD_COMMANDS(pMenu, Table)	for(uint uItem = 0; uItem < sizeof(Table) / sizeof(Table[0]); uItem++) \
	{ \
		this->Commands.Add((pMenu)->Add(Table[uItem].sText, this, &FormDesigner::OnCommand)); \
		this->Commands[this->Commands.Count() - 1]->SetTag((void *)(size_t)Table[uItem].eCommand); \
	}

	this->Menu.Opening.Add(this, &FormDesigner::OnMenu);
	(void)this->Menu.Add("Go to the &code", this, &FormDesigner::OnHandlerItem);
	(void)this->Menu.Add("Display as &text", this, &FormDesigner::OnTextItem);
	this->Menu.AddSeparator();
	this->pCutItem = this->Menu.Add("Cu&t", this, &FormDesigner::OnCutItem);
	this->pCopyItem = this->Menu.Add("C&opy", this, &FormDesigner::OnCopyItem);
	this->pPasteItem = this->Menu.Add("&Paste", this, &FormDesigner::OnPasteItem);
	this->pDeleteItem = this->Menu.Add("&Delete", this, &FormDesigner::OnDeleteItem);
	this->Menu.AddSeparator();
	ContextMenu *pAlign = this->Menu.AddSubMenu("&Align");
	ADD_COMMANDS(pAlign, gAlign)
	ContextMenu *pSize = this->Menu.AddSubMenu("Same &size");
	ADD_COMMANDS(pSize, gSizes)
	ContextMenu *pPlace = this->Menu.AddSubMenu("P&lace");
	ADD_COMMANDS(pPlace, gPlaces)
	this->Menu.AddSeparator();
	this->Commands.Add(this->Menu.Add("Bring to &front", this, &FormDesigner::OnCommand));
	this->Commands[this->Commands.Count() - 1]->SetTag((void *)(size_t)COMMAND_FRONT);
	this->Commands.Add(this->Menu.Add("Send to &back", this, &FormDesigner::OnCommand));
	this->Commands[this->Commands.Count() - 1]->SetTag((void *)(size_t)COMMAND_BACK);
	this->pOrderItem = this->Menu.Add("Order of Ta&b", this, &FormDesigner::OnOrderItem);
	this->pOrderItem->SetShortcut(KEY_D, KEYMOD_CTRL);
	this->pGridItem = this->Menu.Add("&Grid", this, &FormDesigner::OnGridItem);
#undef ADD_COMMANDS
}

void FormDesigner::OnMenu(Component *pSender)
{
	const uint uSelected = this->Selection().Count();
	this->pCutItem->SetEnabled(uSelected > 0);
	this->pCopyItem->SetEnabled(uSelected > 0);
	this->pDeleteItem->SetEnabled(uSelected > 0);
	this->pPasteItem->SetEnabled(this->CanPaste());
	this->pGridItem->SetChecked(this->Surface.Grid());
	this->pOrderItem->SetChecked(this->Surface.Ordering());
	for(uint uCommand = 0; uCommand < this->Commands.Count(); uCommand++)
	{
		const DESIGNCOMMAND eCommand = (DESIGNCOMMAND)(size_t)this->Commands[uCommand]->Tag();
		const uint uNeeded = (eCommand <= COMMAND_SIZE) ? 2 : (eCommand == COMMAND_SPACE_X || eCommand == COMMAND_SPACE_Y) ? 3 : 1;
		this->Commands[uCommand]->SetEnabled(uSelected >= uNeeded);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Where everything is.

void FormDesigner::OnResize(void)
{
	Control::OnResize();
	this->Layout();
}

void FormDesigner::Layout(void)
{
	const int iMaxPane = this->iWidth - this->iToolWidth - 2 * SPLITTER_SIZE - MIN_WIDTH;
	const int iPane = (this->iPaneWidth < iMaxPane) ? this->iPaneWidth : (iMaxPane > MIN_WIDTH) ? iMaxPane : MIN_WIDTH;
	const int iLeft = this->iToolWidth + SPLITTER_SIZE;
	const int iRight = this->iWidth - iPane - SPLITTER_SIZE;
	this->Tools.SetBounds(0, 0, this->iToolWidth, this->iHeight);
	this->ToolBar.SetBounds(this->iToolWidth, 0, SPLITTER_SIZE, this->iHeight);
	this->ToolBar.SetLimits(MIN_WIDTH, iRight - SPLITTER_SIZE - MIN_WIDTH);
	this->PaneBar.SetBounds(iRight, 0, SPLITTER_SIZE, this->iHeight);
	this->PaneBar.SetLimits(iLeft + MIN_WIDTH, this->iWidth - SPLITTER_SIZE - MIN_WIDTH);
	this->Pane.SetBounds(iRight + SPLITTER_SIZE, 0, iPane, this->iHeight);

	const int iContentWidth = this->Surface.ContentWidth();
	const int iContentHeight = this->Surface.ContentHeight();
	int iViewWidth = iRight - iLeft;
	int iViewHeight = this->iHeight;
	const bool bAcross = iContentWidth > iViewWidth;
	iViewHeight -= bAcross ? SCROLLBAR_SIZE : 0;
	const bool bDown = iContentHeight > iViewHeight;
	iViewWidth -= bDown ? SCROLLBAR_SIZE : 0;
	const bool bBoth = bDown && !bAcross && iContentWidth > iViewWidth;	//The one bar takes the room that makes the other one necessary.
	iViewHeight -= bBoth ? SCROLLBAR_SIZE : 0;
	this->HBar.SetVisible(bAcross || bBoth);
	this->VBar.SetVisible(bDown);
	this->Surface.SetBounds(iLeft, 0, iViewWidth, iViewHeight);
	this->HBar.SetBounds(iLeft, iViewHeight, iViewWidth, SCROLLBAR_SIZE);
	this->VBar.SetBounds(iLeft + iViewWidth, 0, SCROLLBAR_SIZE, iViewHeight);
	this->HBar.SetRange(iContentWidth, iViewWidth);
	this->VBar.SetRange(iContentHeight, iViewHeight);
	this->OnScroll(this);
}

void FormDesigner::OnBar(Component *pSender)
{
	if(pSender == &this->ToolBar)
	{
		this->iToolWidth = this->ToolBar.Position();
	}
	else{
		this->iPaneWidth = this->iWidth - this->PaneBar.Position() - SPLITTER_SIZE;
	}
	this->Layout();
}

void FormDesigner::OnScroll(Component *pSender)
{
	this->Surface.SetScroll(this->HBar.Value(), this->VBar.Value());
}

Rect FormDesigner::SizeOf(const FormItem &Item)
{
	const bool bForm = Item.Type.IsEmpty();
	const PROPERTYTYPE *pType = ControlTypes::FindProperty(FormFile::TypeOf(Item), bForm ? "ClientSize" : "Size");
	const String Size = pType ? Item.Value(pType->sName) : String();
	String Ignored;
	if(!Size.IsEmpty() && FormFile::CheckValue(pType, Size, &Ignored))
	{
		return Rect(0, 0, DesignControls::Number(Size, 0), DesignControls::Number(Size, 1));
	}
	return bForm ? Rect(0, 0, 398, 274) : Rect(0, 0, DEFAULT_WIDTH, DEFAULT_HEIGHT);	//400 x 300 with its frame.
}

Rect FormDesigner::MainBounds(void)
{
	return this->Surface.Bounds(this->Selection().Count() ? this->Selection()[this->Selection().Count() - 1] : String());
}

String FormDesigner::PlaceText(void)
{
	const Rect rMain = this->MainBounds();
	char sPlace[64];
	if(this->Selection().Count())
	{
		snprintf(sPlace, sizeof(sPlace), "%d, %d  %d x %d", rMain.iX, rMain.iY, rMain.iWidth, rMain.iHeight);
	}
	else{
		snprintf(sPlace, sizeof(sPlace), "%d x %d", rMain.iWidth, rMain.iHeight);
	}
	return String(sPlace);
}

void FormDesigner::OnSelection(void)
{
	this->Pane.Fill();
	this->ShowPlace();
}

void FormDesigner::Warn(const String &Text)
{
	MessageBox::Show(this->FindForm(), Text.Text(), TOS_APP_NAME, MB_OK, ICON_WARNING);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The text.

bool FormDesigner::Read(const String &Path, String *pWhy, uint *pLine)
{
	long iLength = 0;
	char *pText = this->pEditor->Text(&iLength);
	FormFile New;
	const bool bOK = pText && New.Parse(Path, String(pText, (uint)iLength), pWhy, pLine);
	free(pText);
	//Two with the same name could not be told apart.
	const List<String> Names = New.Names();
	StringSet Known;
	for(uint uName = 0; uName < Names.Count() && bOK; uName++)
	{
		if(!Known.Add(Names[uName].Text()))
		{
			*pWhy = String("There are two controls ") + Names[uName] + ".";
			*pLine = New.Find(Names[uName].Text())->uLine;
			return false;
		}
	}
	if(bOK)
	{
		this->Form = New;
		this->Surface.Build();
		this->Layout();
		this->OnSelection();
	}
	return bOK;
}

void FormDesigner::Commit(void)
{
	this->pEditor->ReplaceText(this->Form.Text());
	this->Surface.Build();
	this->Layout();
	this->OnSelection();
}

void FormDesigner::Undo(bool bRedo)
{
	String Why;
	uint uLine = 0;
	if(bRedo)
	{
		this->pEditor->Redo();
	}
	else{
		this->pEditor->Undo();
	}
	if(!this->Read(this->Form.Path, &Why, &uLine))
	{
		this->TextWanted.Raise(this); //The text had a mistake at that time.
	}
}

EditTarget *FormDesigner::Target(void)
{
	return this->Pane.Editor() ? this->Pane.Editor() : this->HasKeys() ? (EditTarget *)this : NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The images.

void FormDesigner::SetResources(const String &Path)
{
	for(uint uImage = 0; uImage < this->Images.Count(); uImage++)
	{
		delete this->Images[uImage].pImage;
	}
	this->Images.Clear();
	ResourceFile Resources;
	String Ignored;
	uint uIgnored = 0;
	if(!Path.IsEmpty() && Resources.Load(Path, &Ignored, &uIgnored))
	{
		for(uint uItem = 0; uItem < Resources.Items.Count(); uItem++)
		{
			if(Resources.Items[uItem].eKind == RESOURCE_IMAGE)
			{
				DESIGNIMAGE New;
				New.Name = Resources.Items[uItem].Name;
				New.Path = Resources.FullPath(Resources.Items[uItem].Value);
				New.pImage = NULL;
				this->Images.Add(New);
			}
		}
	}
	this->Surface.Build(); //Nothing uses the old ones any more.
}

Image *FormDesigner::FindImage(const String &Name)
{
	for(uint uImage = 0; uImage < this->Images.Count(); uImage++)
	{
		DESIGNIMAGE &Entry = this->Images[uImage];
		if(Entry.Name.Is(Name.Text()))
		{
			if(!Entry.pImage)
			{
				Entry.pImage = new Image();
				(void)Entry.pImage->Load(Entry.Path.Text());
			}
			return Entry.pImage->IsEmpty() ? NULL : Entry.pImage;
		}
	}
	return NULL;
}

List<String> FormDesigner::ImageNames(void)
{
	List<String> Names;
	for(uint uImage = 0; uImage < this->Images.Count(); uImage++)
	{
		Names.Add(this->Images[uImage].Name);
	}
	return Names;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The toolbox.

void FormDesigner::OnTool(Component *pSender)
{
	const String Tool = (this->Tools.SelectedIndex() > 0) ? this->Tools.SelectedText() : "";
	this->Surface.SetOrdering(false);
	this->Surface.SetTool(Tool);
}

void FormDesigner::PickTool(const String &Type)
{
	this->Tools.SetSelectedIndex(Type.IsEmpty() ? 0 : this->Tools.IndexOf(Type.Text()));
}

void FormDesigner::OnToolDrag(Component *pSender)
{
	if(!this->Surface.Tool().IsEmpty())
	{
		this->FindForm()->DoDragDrop(&this->Tools);
	}
}

bool FormDesigner::IsToolDragged(void)
{
	return this->FindForm()->DragSource() == &this->Tools && this->FindForm()->DragFileCount() == 0;
}

//A double click: in the middle of the form, or of the selected Panel.
void FormDesigner::OnToolActivated(Component *pSender)
{
	if(this->Surface.Tool().IsEmpty())
	{
		return;
	}
	const String Main = this->Selection().Count() ? this->Selection()[this->Selection().Count() - 1] : String();
	const FormItem *pMain = this->Form.Find(Main.Text());
	const bool bPanel = pMain && FormFile::TypeOf(*pMain)->bContainer;
	const Rect rParent = this->Surface.Bounds(bPanel ? Main : String());
	const int iX = (rParent.iWidth / 2 - DEFAULT_WIDTH / 2) / DESIGN_GRID * DESIGN_GRID;
	const int iY = (rParent.iHeight / 2 - PASTE_STEP) / DESIGN_GRID * DESIGN_GRID;
	const String Type = this->Surface.Tool();
	this->FocusSurface();
	this->AddControl(Type, bPanel ? Main : String(), Rect((iX > 0) ? iX : 0, (iY > 0) ? iY : 0, 0, 0));
}

static bool HasName(const List<String> &Names, const String &Name)
{
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		if(Names[uName].Is(Name.Text()))
		{
			return true;
		}
	}
	return false;
}

String FormDesigner::NewName(const String &Type, const List<String> &Taken)
{
	for(uint uNumber = 1; ; uNumber++)
	{
		char sNumber[16];
		snprintf(sNumber, sizeof(sNumber), "%u", uNumber);
		String Ignored;
		if(!HasName(Taken, Type + sNumber) && this->Form.CheckName(Type + sNumber, Type, &Ignored))
		{
			return Type + sNumber;
		}
	}
}

//At a free place: exactly over another one it would not be seen.
static void MoveAway(const FormItem *pParent, FormItem *pNew)
{
	bool bFree = pNew->Value("Location").IsEmpty();
	while(!bFree)
	{
		bFree = true;
		for(uint uChild = 0; uChild < pParent->Children.Count() && bFree; uChild++)
		{
			bFree = !pParent->Children[uChild].Value("Location").Is(pNew->Value("Location").Text());
		}
		if(!bFree)
		{
			char sPlace[32];
			snprintf(sPlace, sizeof(sPlace), "%d, %d", DesignControls::Number(pNew->Value("Location"), 0) + PASTE_STEP,
				DesignControls::Number(pNew->Value("Location"), 1) + PASTE_STEP);
			pNew->Set("Location", String(sPlace));
		}
	}
}

void FormDesigner::AddControl(String Type, const String &Container, const Rect &rPlace)
{
	FormItem New;
	this->PickTool(String());
	if(Type.Is(TOOL_OWN))
	{
		OwnControlForm Dialog;
		if(Dialog.ShowDialog(this->FindForm()) != DIALOG_OK)
		{
			return;
		}
		Type = Dialog.Class();
		New.Include = Dialog.Header();
	}
	New.Type = Type;
	New.Name = this->NewName(Type, this->Form.Names());
	const CONTROLTYPE *pType = FormFile::TypeOf(New);
	FormItem *pParent = Container.IsEmpty() ? NULL : this->Form.Find(Container.Text());
	pParent = (pParent && pType->bVisible) ? pParent : &this->Form.Form; //A Timer is on the form itself.
	if(pType->bVisible)
	{
		if(Type.Is("Button") || Type.Is("CheckBox") || Type.Is("RadioButton") || Type.Is("Label"))
		{
			New.Set("Text", New.Name);
		}
		char sPair[32];
		snprintf(sPair, sizeof(sPair), "%d, %d", rPlace.iX, rPlace.iY);
		New.Set("Location", String(sPair));
		MoveAway(pParent, &New);
		Rect rSize = rPlace;
		if(rSize.iWidth == 0 || rSize.iHeight == 0)
		{
			//As it is by itself. An ImageBox has no size then, and in the code it must have one.
			Control *pControl = DesignControls::Create(New);
			rSize = pControl->Bounds();
			delete pControl;
			rSize = (rSize.iWidth && rSize.iHeight) ? rSize : Rect(0, 0, DEFAULT_WIDTH, DEFAULT_HEIGHT);
		}
		if(!ControlTypes::FindProperty(pType, "AutoSize"))
		{
			snprintf(sPair, sizeof(sPair), "%d, %d", rSize.iWidth, rSize.iHeight);
			New.Set("Size", String(sPair));
		}
	}
	pParent->Children.Add(New);
	this->Commit();
	this->Surface.Select(New.Name);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Changes.

List<FormItem *> FormDesigner::SelectedItems(void)
{
	List<FormItem *> Items;
	for(uint uName = 0; uName < this->Selection().Count(); uName++)
	{
		FormItem *pItem = this->Form.Find(this->Selection()[uName].Text());
		if(pItem)
		{
			Items.Add(pItem);
		}
	}
	if(!Items.Count())
	{
		Items.Add(&this->Form.Form);
	}
	return Items;
}

void FormDesigner::MoveInto(const String &Name, const String &Container, const String &Location)
{
	uint uIndex = 0;
	FormItem *pOld = this->Form.ParentOf(Name.Text(), &uIndex);
	if(!pOld)
	{
		return;
	}
	FormItem Moved = pOld->Children[uIndex];
	pOld->Children.Remove(uIndex);
	Moved.Set("Location", Location);
	FormItem *pNew = Container.IsEmpty() ? &this->Form.Form : this->Form.Find(Container.Text());
	pNew->Children.Add(Moved);
}

//A property like AcceptButton that names a control which is gone, or has another name now.
static void ReplaceControl(FormItem *pForm, const String &Old, const String &New)
{
	const List<const PROPERTYTYPE *> Properties = ControlTypes::Properties(ControlTypes::FormType());
	for(uint uProperty = 0; uProperty < Properties.Count(); uProperty++)
	{
		if(Properties[uProperty]->eKind == PROPERTY_CONTROL && pForm->Value(Properties[uProperty]->sName).Is(Old.Text()))
		{
			pForm->Set(Properties[uProperty]->sName, New);
		}
	}
}

static void ForgetControls(FormItem *pForm, const FormItem &Gone)
{
	ReplaceControl(pForm, Gone.Name, String());
	for(uint uChild = 0; uChild < Gone.Children.Count(); uChild++)
	{
		ForgetControls(pForm, Gone.Children[uChild]);
	}
}

void FormDesigner::Delete(void)
{
	const List<String> Names = this->Surface.Outermost();
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		uint uIndex = 0;
		FormItem *pParent = this->Form.ParentOf(Names[uName].Text(), &uIndex);
		if(pParent)
		{
			const FormItem Gone = pParent->Children[uIndex];
			pParent->Children.Remove(uIndex);
			ForgetControls(&this->Form.Form, Gone);
		}
	}
	if(Names.Count())
	{
		this->Commit();
	}
}

bool FormDesigner::Rename(const String &New, String *pWhy)
{
	if(this->Selection().Count() != 1)
	{
		return true;
	}
	FormItem *pItem = this->Form.Find(this->Selection()[0].Text());
	if(!this->Form.CheckName(New, pItem->Type, pWhy))
	{
		return false;
	}
	if(this->Form.Find(New.Text()))
	{
		*pWhy = String("There is a control ") + New + " already.";
		return false;
	}
	ReplaceControl(&this->Form.Form, pItem->Name, New);
	pItem->Name = New;
	this->pEditor->ReplaceText(this->Form.Text());
	this->Surface.Build();
	this->Surface.Select(New);
	return true;
}

void FormDesigner::SetProperty(const String &Name, const String &Value)
{
	const List<FormItem *> Items = this->SelectedItems();
	for(uint uItem = 0; uItem < Items.Count(); uItem++)
	{
		const PROPERTYTYPE *pType = ControlTypes::FindProperty(FormFile::TypeOf(*Items[uItem]), Name.Text());
		//What it is by itself does not have to be in the file.
		const bool bDefault = pType && DesignControls::Default(*Items[uItem], pType).Is(Value.Text());
		Items[uItem]->Set(Name.Text(), bDefault ? String() : Value);
		if(Name.Is("Size") && !Value.IsEmpty() && ControlTypes::FindProperty(FormFile::TypeOf(*Items[uItem]), "AutoSize"))
		{
			Items[uItem]->Set("AutoSize", String("false"));
		}
	}
	this->Commit();
}

void FormDesigner::OnCommand(Component *pSender)
{
	this->Arrange((DESIGNCOMMAND)(size_t)((MenuItem *)pSender)->Tag());
}

typedef struct _tag_Arranged_Item { uint uItem; Rect rPlace; } ARRANGEDITEM;

static int CompareX(const ARRANGEDITEM &First, const ARRANGEDITEM &Second)
{
	return First.rPlace.iX - Second.rPlace.iX;
}

static int CompareY(const ARRANGEDITEM &First, const ARRANGEDITEM &Second)
{
	return First.rPlace.iY - Second.rPlace.iY;
}

void FormDesigner::Arrange(DESIGNCOMMAND eCommand)
{
	if(eCommand == COMMAND_FRONT || eCommand == COMMAND_BACK)
	{
		this->Order(eCommand == COMMAND_FRONT);
		return;
	}
	//Those that are on the same parent as the main one: the places of others can not be compared.
	const List<String> &Names = this->Selection();
	const Rect rMain = this->MainBounds();
	const int iMain = Names.Count() ? this->Surface.IndexOf(Names[Names.Count() - 1]) : -1;
	List<ARRANGEDITEM> Places;
	Rect rAll;
	int iWidths = 0;
	int iHeights = 0;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		ARRANGEDITEM Place;
		Place.uItem = this->Surface.IndexOf(Names[uName]);
		Place.rPlace = this->Surface.Bounds(Names[uName]);
		if(this->Surface.Item(Place.uItem).pControl && this->Surface.Item(Place.uItem).iParent == this->Surface.Item(iMain).iParent)
		{
			Places.Add(Place);
			rAll = rAll.Union(Place.rPlace);
			iWidths += Place.rPlace.iWidth;
			iHeights += Place.rPlace.iHeight;
		}
	}
	if(!Places.Count())
	{
		return;
	}
	Control *pParent = this->Surface.Item(iMain).pControl ? this->Surface.Item(iMain).pControl->Parent() : NULL;
	const int iMoveX = pParent ? (pParent->ClientWidth() - rAll.iWidth) / 2 - rAll.iX : 0;
	const int iMoveY = pParent ? (pParent->ClientHeight() - rAll.iHeight) / 2 - rAll.iY : 0;
	const int iGaps = (int)Places.Count() - 1;
	Places.Sort((eCommand == COMMAND_SPACE_X) ? CompareX : CompareY);
	int iX = rAll.iX;		//For the same space: where the next one starts.
	int iY = rAll.iY;
	for(uint uPlace = 0; uPlace < Places.Count(); uPlace++)
	{
		Rect rNew = Places[uPlace].rPlace;
		const int iLeft = iGaps - (int)uPlace;		//Gaps after this one.
		switch(eCommand)
		{
			case COMMAND_LEFT:		rNew.iX = rMain.iX;								break;
			case COMMAND_RIGHT:		rNew.iX = rMain.Right() - rNew.iWidth;			break;
			case COMMAND_TOP:		rNew.iY = rMain.iY;								break;
			case COMMAND_BOTTOM:	rNew.iY = rMain.Bottom() - rNew.iHeight;		break;
			case COMMAND_WIDTH:		rNew.iWidth = rMain.iWidth;						break;
			case COMMAND_HEIGHT:	rNew.iHeight = rMain.iHeight;					break;
			case COMMAND_SIZE:		rNew.iWidth = rMain.iWidth; rNew.iHeight = rMain.iHeight; break;
			case COMMAND_CENTER_X:	rNew.iX += iMoveX;								break;
			case COMMAND_CENTER_Y:	rNew.iY += iMoveY;								break;
			case COMMAND_SPACE_X:
				rNew.iX = iX;
				iWidths -= rNew.iWidth;
				iX += rNew.iWidth + (iLeft ? (rAll.Right() - iX - rNew.iWidth - iWidths) / iLeft : 0);
				break;
			case COMMAND_SPACE_Y:
				rNew.iY = iY;
				iHeights -= rNew.iHeight;
				iY += rNew.iHeight + (iLeft ? (rAll.Bottom() - iY - rNew.iHeight - iHeights) / iLeft : 0);
				break;
			default:
				break;
		}
		this->Surface.SetItemBounds(Places[uPlace].uItem, rNew);
	}
	if(this->Surface.Store())
	{
		this->Commit();
	}
}

void FormDesigner::Order(bool bFront)
{
	//In the order that they had among each other.
	const List<String> All = this->Form.Names();
	const List<String> Names = this->Surface.Outermost();
	uint uPlaced = 0;
	for(uint uName = 0; uName < All.Count(); uName++)
	{
		uint uIndex = 0;
		FormItem *pParent = HasName(Names, All[uName]) ? this->Form.ParentOf(All[uName].Text(), &uIndex) : NULL;
		if(pParent)
		{
			const FormItem Moved = pParent->Children[uIndex];
			pParent->Children.Remove(uIndex);
			uPlaced = (uPlaced < pParent->Children.Count()) ? uPlaced : 0;
			pParent->Children.Insert(bFront ? pParent->Children.Count() : uPlaced++, Moved);
		}
	}
	this->Commit();
}

bool FormDesigner::HasOrder(const String &Name) const
{
	return HasName(this->Ordered, Name);
}

void FormDesigner::GiveOrder(const String &Name)
{
	uint uIndex = 0;
	FormItem *pParent = this->Form.ParentOf(Name.Text(), &uIndex);
	if(!pParent || this->HasOrder(Name))
	{
		return;
	}
	uint uNew = 0;
	for(uint uChild = 0; uChild < pParent->Children.Count(); uChild++)
	{
		uNew += this->HasOrder(pParent->Children[uChild].Name) ? 1 : 0;
	}
	const FormItem Moved = pParent->Children[uIndex];
	pParent->Children.Remove(uIndex);
	pParent->Children.Insert(uNew, Moved);
	this->Ordered.Add(Name);
	this->Commit();
	const List<String> Names = this->Form.Names();
	uint uAll = 0;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		uAll += FormFile::TypeOf(*this->Form.Find(Names[uName].Text()))->bVisible ? 1 : 0;
	}
	if(this->Ordered.Count() == uAll)
	{
		this->Surface.SetOrdering(false);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The clipboard.

void FormDesigner::Copy(void)
{
	FormFile Copied;
	const List<String> All = this->Form.Names();
	const List<String> Names = this->Surface.Outermost();
	for(uint uName = 0; uName < All.Count(); uName++)
	{
		if(HasName(Names, All[uName]))
		{
			Copied.Form.Children.Add(*this->Form.Find(All[uName].Text()));
		}
	}
	if(Names.Count())
	{
		//Without the "\r": the clipboard has none.
		const String Text = Copied.Text();
		String Lines;
		for(const char *sText = Text.Text(); *sText; sText++)
		{
			Lines += (*sText != '\r') ? String(sText, 1) : String();
		}
		(void)Clipboard::SetText(Lines.Text(), Lines.Length());
	}
}

void FormDesigner::Cut(void)
{
	this->Copy();
	this->Delete();
}

bool FormDesigner::CanPaste(void)
{
	uint uLength = 0;
	char *pText = Clipboard::HasText() ? Clipboard::GetText(&uLength) : NULL;
	const bool bCan = pText && strncmp(pText, CLIP_START, strlen(CLIP_START)) == 0;
	free(pText);
	return bCan;
}

void FormDesigner::NameCopies(FormItem *pItem, List<String> *pTaken)
{
	if(HasName(*pTaken, pItem->Name))
	{
		pItem->Name = this->NewName(pItem->Type, *pTaken);
	}
	pTaken->Add(pItem->Name);
	for(uint uChild = 0; uChild < pItem->Children.Count(); uChild++)
	{
		this->NameCopies(&pItem->Children[uChild], pTaken);
	}
}

void FormDesigner::Paste(void)
{
	uint uLength = 0;
	char *pText = this->CanPaste() ? Clipboard::GetText(&uLength) : NULL;
	FormFile Pasted;
	String Why;
	uint uLine = 0;
	const bool bOK = pText && Pasted.Parse(this->Form.Path, String(pText, uLength), &Why, &uLine);
	free(pText);
	if(!bOK || !Pasted.Form.Children.Count())
	{
		if(!Why.IsEmpty())
		{
			this->Warn(Why);
		}
		return;
	}
	//On the selected Panel, or next to what is selected.
	FormItem *pParent = &this->Form.Form;
	if(this->Selection().Count())
	{
		uint uIgnored = 0;
		const String &Main = this->Selection()[this->Selection().Count() - 1];
		FormItem *pMain = this->Form.Find(Main.Text());
		pParent = FormFile::TypeOf(*pMain)->bContainer ? pMain : this->Form.ParentOf(Main.Text(), &uIgnored);
	}
	//On a smaller parent than before they could be outside: then all of them go to its corner, as they were to each other.
	const Rect rParent = this->Surface.Bounds(pParent->Name);
	int iLeft = rParent.iWidth;
	int iTop = rParent.iHeight;
	bool bOutside = false;
	for(uint uChild = 0; uChild < Pasted.Form.Children.Count(); uChild++)
	{
		const String Location = Pasted.Form.Children[uChild].Value("Location");
		const int iX = DesignControls::Number(Location, 0);
		const int iY = DesignControls::Number(Location, 1);
		if(!Location.IsEmpty())
		{
			iLeft = (iX < iLeft) ? iX : iLeft;
			iTop = (iY < iTop) ? iY : iTop;
			bOutside = bOutside || iX + PASTE_STEP > rParent.iWidth || iY + PASTE_STEP > rParent.iHeight;
		}
	}
	List<String> Taken = this->Form.Names();
	List<String> New;
	for(uint uChild = 0; uChild < Pasted.Form.Children.Count(); uChild++)
	{
		FormItem Item = Pasted.Form.Children[uChild];
		this->NameCopies(&Item, &Taken);
		const String Location = Item.Value("Location");
		if(bOutside && !Location.IsEmpty())
		{
			char sPlace[32];
			snprintf(sPlace, sizeof(sPlace), "%d, %d", DesignControls::Number(Location, 0) - iLeft + PASTE_STEP, DesignControls::Number(Location, 1) - iTop + PASTE_STEP);
			Item.Set("Location", String(sPlace));
		}
		MoveAway(pParent, &Item);
		New.Add(Item.Name);
		pParent->Children.Add(Item);
	}
	this->Commit();
	this->Surface.SetSelection(New);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The functions for events.

static void AddHandlers(const FormItem &Item, StringSet *pNames)
{
	const List<String> Events = ControlTypes::Events(FormFile::TypeOf(Item));
	for(uint uEvent = 0; uEvent < Events.Count(); uEvent++)
	{
		const String Name = Item.Value(Events[uEvent].Text());
		if(!Name.IsEmpty())
		{
			(void)pNames->Add(Name.Text());
		}
	}
	for(uint uChild = 0; uChild < Item.Children.Count(); uChild++)
	{
		AddHandlers(Item.Children[uChild], pNames);
	}
}

List<String> FormDesigner::Handlers(void)
{
	StringSet Names;
	AddHandlers(this->Form.Form, &Names);
	List<String> All;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		All.Add(String(Names.Text(uName)));
	}
	return All;
}

List<String> FormDesigner::Buttons(void)
{
	const List<String> Names = this->Form.Names();
	List<String> Found;
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		if(this->Form.Find(Names[uName].Text())->Type.Is("Button"))
		{
			Found.Add(Names[uName]);
		}
	}
	return Found;
}

//The one that a double click is for.
static String UsualEvent(const FormItem &Item)
{
	static const struct { const char *sType; const char *sEvent; } gUsual[] = { { "TextBox", "TextChanged" }, { "TextEditor", "Changed" }, { "Button", "Click" } };
	for(uint uType = 0; uType < sizeof(gUsual) / sizeof(gUsual[0]); uType++)
	{
		if(Item.Type.Is(gUsual[uType].sType))
		{
			return gUsual[uType].sEvent;
		}
	}
	return ControlTypes::Events(FormFile::TypeOf(Item))[0]; //Its own come first.
}

String FormDesigner::HandlerFor(const String &Event)
{
	const List<FormItem *> Items = this->SelectedItems();
	const FormItem *pMain = Items[Items.Count() - 1];
	const String Now = pMain->Value(Event.Text());
	if(!Now.IsEmpty())
	{
		return Now;
	}
	const String Base = String("On") + (pMain->Name.IsEmpty() ? String("Form") : pMain->Name) + (Event.Is("Click") ? String() : Event);
	String Name = Base;
	String Ignored;
	for(uint uNumber = 2; !this->Form.CheckHandler(Name, Event, &Ignored); uNumber++)
	{
		char sNumber[16];
		snprintf(sNumber, sizeof(sNumber), "%u", uNumber);
		Name = Base + sNumber;
	}
	return Name;
}

void FormDesigner::OpenHandler(const String &Event)
{
	this->Wanted = String();
	if(this->Selection().Count() || !Event.IsEmpty())
	{
		const List<FormItem *> Items = this->SelectedItems();
		const String Which = Event.IsEmpty() ? UsualEvent(*Items[Items.Count() - 1]) : Event;
		const String Name = this->HandlerFor(Which);
		if(!Items[Items.Count() - 1]->Value(Which.Text()).Is(Name.Text()))
		{
			this->SetProperty(Which, Name);
		}
		this->Wanted = Name;
	}
	this->HandlerWanted.Raise(this);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
