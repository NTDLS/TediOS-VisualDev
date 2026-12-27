////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FORMFILE_CPP_
#define _VISUALDEV_FORMFILE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FormFile, see FormFile.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"
#include "Common/Text/Text.h"

#include "Common/BuildTools/Files.h"
#include "CodeFile.h"
#include "ResourceFile.h"
#include "FormFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The words of the file that are no properties.
#define WORD_TYPE		"Type"
#define WORD_INCLUDE	"Include"
#define WORD_CONTROLS	"Controls"

static bool Mistake(const String &Text, uint uAtLine, String *pWhy, uint *pLine)
{
	*pWhy = Text;
	*pLine = uAtLine;
	return false;
}

List<String> FormFile::PartsOf(const String &Value, PROPERTYKIND eKind)
{
	const char * const sBetween = (eKind == PROPERTY_LINES) ? "\n" : ", ";
	List<String> Parts;
	const char *sText = Value.Text();
	while(true)
	{
		const int iEnd = InStr(sBetween, sText);
		Parts.Add((iEnd >= 0) ? String(sText, iEnd) : String(sText));
		if(iEnd < 0)
		{
			return Parts;
		}
		sText += iEnd + strlen(sBetween);
	}
}

static bool IsNumber(const String &Text)
{
	const char *sText = Text.Text() + (Text.Text()[0] == '-' ? 1 : 0);
	const uint uDigits = strlen(sText);
	for(const char *sChar = sText; *sChar; sChar++)
	{
		if(!CodeFile::IsDigit(*sChar))
		{
			return false;
		}
	}
	return uDigits > 0 && uDigits < 10 && (uDigits == 1 || sText[0] != '0'); //C++ reads 010 as 8.
}

static bool IsColor(const String &Text)
{
	const char *sText = Text.Text();
	if(sText[0] != '0' || sText[1] != 'x')
	{
		return ControlTypes::IsColorName(sText);
	}
	const uint uDigits = strlen(sText + 2);
	for(const char *sChar = sText + 2; *sChar; sChar++)
	{
		const char cChar = ToUpper(*sChar);
		if(!CodeFile::IsDigit(cChar) && (cChar < 'A' || cChar > 'F'))
		{
			return false;
		}
	}
	return uDigits > 0 && uDigits <= 6;
}

String FormFile::Joined(const List<String> &Parts, const char *sBetween)
{
	String All;
	for(uint uPart = 0; uPart < Parts.Count(); uPart++)
	{
		All += uPart ? sBetween : "";
		All += Parts[uPart];
	}
	return All;
}

const CONTROLTYPE *FormFile::TypeOf(const FormItem &Item)
{
	if(Item.Type.IsEmpty())
	{
		return ControlTypes::FormType();
	}
	const CONTROLTYPE *pType = ControlTypes::Find(Item.Type.Text());
	return pType ? pType : ControlTypes::CustomType();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//FormItem

const FormProperty *FormItem::Find(const char *sProperty) const
{
	for(uint uProperty = 0; uProperty < this->Properties.Count(); uProperty++)
	{
		if(this->Properties[uProperty].Name.Is(sProperty))
		{
			return &this->Properties[uProperty];
		}
	}
	return NULL;
}

String FormItem::Value(const char *sProperty) const
{
	const FormProperty *pProperty = this->Find(sProperty);
	return pProperty ? pProperty->Value : String();
}

//Its place in the table, events after all properties.
static uint PlaceOf(const List<const PROPERTYTYPE *> &All, const String &Name)
{
	uint uPlace = 0;
	while(uPlace < All.Count() && !Name.Is(All[uPlace]->sName))
	{
		uPlace++;
	}
	return uPlace;
}

void FormItem::Set(const char *sProperty, const String &Value)
{
	const List<const PROPERTYTYPE *> All = ControlTypes::Properties(FormFile::TypeOf(*this));
	const uint uPlace = PlaceOf(All, sProperty);
	uint uBefore = this->Properties.Count();
	for(uint uProperty = 0; uProperty < this->Properties.Count(); uProperty++)
	{
		if(this->Properties[uProperty].Name.Is(sProperty))
		{
			if(Value.IsEmpty())
			{
				this->Properties.Remove(uProperty);
			}
			else{
				this->Properties[uProperty].Value = Value;
			}
			return;
		}
		if(uBefore == this->Properties.Count() && PlaceOf(All, this->Properties[uProperty].Name) > uPlace)
		{
			uBefore = uProperty;
		}
	}
	if(!Value.IsEmpty())
	{
		FormProperty Property;
		Property.Name = sProperty;
		Property.Value = Value;
		this->Properties.Insert(uBefore, Property);
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool FormFile::IsFormFile(const String &Path)
{
	return Files::Extension(Path).IsSameName(FORM_EXTENSION);
}

String FormFile::ClassName(void) const
{
	return Files::WithoutExtension(Files::Name(this->Path));
}

String FormFile::HeaderPath(void) const
{
	return Files::WithoutExtension(this->Path) + FORM_DESIGN ".h";
}

String FormFile::SourcePath(void) const
{
	return Files::WithoutExtension(this->Path) + FORM_DESIGN ".cpp";
}

void FormFile::Start(const String &Path)
{
	this->Path = Path;
	const String Name = this->ClassName();
	this->Comments = String("# The form ") + Name + ". Visual Dev makes " + Name + FORM_DESIGN ".h from it, see Documentation/Guide/Forms.md.\r\n";
	this->Form = FormItem();
	this->Ending = String();
}

bool FormFile::CheckValue(const PROPERTYTYPE *pType, const String &Value, String *pWhy)
{
	const String Name = String(pType->sName) + " ";
	bool bOK = true;
	switch(pType->eKind)
	{
		case PROPERTY_NUMBER:
			bOK = IsNumber(Value);
			*pWhy = Name + "needs a whole number.";
			break;
		case PROPERTY_PAIR:
		{
			const List<String> Parts = PartsOf(Value, pType->eKind);
			bOK = Parts.Count() == 2 && IsNumber(Parts[0]) && IsNumber(Parts[1]);
			*pWhy = Name + "needs two whole numbers, like [20, 60].";
			break;
		}
		case PROPERTY_BOOL:
		case PROPERTY_CONSTRUCTOR:
		case PROPERTY_START:
			bOK = Value.Is("true") || Value.Is("false");
			*pWhy = Name + "is true or false.";
			break;
		case PROPERTY_COLOR:
			bOK = IsColor(Value);
			*pWhy = Name + "needs a color, like 0xE0E0E0, or one of the theme, like COLOR_CONTENT.";
			break;
		case PROPERTY_OPTION:
		case PROPERTY_FLAGS:
		{
			const List<String> Parts = PartsOf(Value, pType->eKind);
			for(uint uPart = 0; uPart < Parts.Count(); uPart++)
			{
				bOK = bOK && !ControlTypes::OptionConstant(pType, Parts[uPart].Text()).IsEmpty() && (!uPart || pType->eKind == PROPERTY_FLAGS);
			}
			*pWhy = Name + ((pType->eKind == PROPERTY_OPTION) ? "is one of " : "is any of ") + Joined(ControlTypes::OptionNames(pType), ", ") + ".";
			break;
		}
		case PROPERTY_CHARACTER:
			bOK = Value.Length() == 1;
			*pWhy = Name + "is one character.";
			break;
		default:
			break;
	}
	return bOK;
}

bool FormFile::CheckName(const String &Name, const String &Type, String *pWhy) const
{
	if(!CodeFile::IsName(Name.Text()))
	{
		*pWhy = String("\"") + Name + "\" can not be a name in C++: use letters, digits and _, start with a letter, and no word of the language.";
		return false;
	}
	*pWhy = Name + " is something else in a form already. Use another name, like My" + Name + ".";
	return !ControlTypes::IsReserved(Name.Text()) && !ControlTypes::Find(Name.Text()) && !Name.Is(Type.Text()) && !Name.Is(this->ClassName().Text());
}

bool FormFile::CheckHandler(const String &Name, const String &Event, String *pWhy) const
{
	const bool bName = CodeFile::IsName(Name.Text());
	*pWhy = String("\"") + Name + "\" can not be the name of the function for " + Event + (bName ? ": it is something else in this form already." : ".");
	return bName && !ControlTypes::IsReserved(Name.Text()) && !ControlTypes::Find(Name.Text()) && !this->Find(Name.Text()) && !Name.Is(this->ClassName().Text());
}

static const FormItem *FindIn(const FormItem &Parent, const char *sName)
{
	const FormItem *pFound = NULL;
	for(uint uChild = 0; uChild < Parent.Children.Count() && !pFound; uChild++)
	{
		pFound = Parent.Children[uChild].Name.Is(sName) ? &Parent.Children[uChild] : FindIn(Parent.Children[uChild], sName);
	}
	return pFound;
}

const FormItem *FormFile::Find(const char *sName) const
{
	return FindIn(this->Form, sName);
}

FormItem *FormFile::Find(const char *sName)
{
	return const_cast<FormItem *>(FindIn(this->Form, sName));
}

static FormItem *FindParent(FormItem *pParent, const char *sName, uint *pIndex)
{
	for(uint uChild = 0; uChild < pParent->Children.Count(); uChild++)
	{
		if(pParent->Children[uChild].Name.Is(sName))
		{
			*pIndex = uChild;
			return pParent;
		}
		FormItem *pFound = FindParent(&pParent->Children[uChild], sName, pIndex);
		if(pFound)
		{
			return pFound;
		}
	}
	return NULL;
}

FormItem *FormFile::ParentOf(const char *sName, uint *pIndex)
{
	return FindParent(&this->Form, sName, pIndex);
}

static void AddNamesOf(const FormItem &Parent, List<String> *pOut)
{
	for(uint uChild = 0; uChild < Parent.Children.Count(); uChild++)
	{
		pOut->Add(Parent.Children[uChild].Name);
		AddNamesOf(Parent.Children[uChild], pOut);
	}
}

List<String> FormFile::Names(void) const
{
	List<String> All;
	AddNamesOf(this->Form, &All);
	return All;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The comments of a file, which the reader of yaml does not have.

class FormComments {
public:
	FormComments(const String &Text, uint uFirst);		//uFirst: how many lines at the start are something else.
	String Above(uint uLine);							//Those between the last call and this line, which counts from 1.
	String Behind(uint uLine);							//With its #. Only for the first call for this line: in { } more than one can be in it.
	String Rest(void) { return this->Above(this->Lines.Count() + 1); }

private:
	List<String> Lines;
	uint uUsed;
	uint uNoted;										//The last line whose comment Behind() returned.
};

FormComments::FormComments(const String &Text, uint uFirst)
{
	String Line;
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		if(*sText == '\n')
		{
			this->Lines.Add(Line);
			Line = String();
		}
		else if(*sText != '\r' && !(Line.IsEmpty() && *sText == ' '))
		{
			Line += *sText;
		}
	}
	if(!Line.IsEmpty())
	{
		this->Lines.Add(Line);
	}
	this->uUsed = uFirst;
	this->uNoted = 0;
}

String FormComments::Above(uint uLine)
{
	uint uFirst = uLine - 1;
	while(uFirst > this->uUsed && (this->Lines[uFirst - 1].IsEmpty() || this->Lines[uFirst - 1].Text()[0] == '#'))
	{
		uFirst--;
	}
	String All;
	for(; uFirst + 1 < uLine; uFirst++)
	{
		All += this->Lines[uFirst] + "\n";
	}
	this->uUsed = (uLine > this->uUsed) ? uLine : this->uUsed;
	return All;
}

String FormComments::Behind(uint uLine)
{
	if(uLine <= this->uNoted)
	{
		return String();
	}
	const char *sText = (uLine && uLine <= this->Lines.Count()) ? this->Lines[uLine - 1].Text() : "";
	char cQuote = '\0';
	char cBefore = ' ';			//The last one that is no space.
	for(uint uChar = 0; sText[uChar]; uChar++)
	{
		const char cChar = sText[uChar];
		if(cQuote)
		{
			uChar += (cQuote == '"' && cChar == '\\' && sText[uChar + 1]) ? 1 : 0;
			cQuote = (cChar == cQuote) ? '\0' : cQuote;
		}
		else if((cChar == '"' || cChar == '\'') && (cBefore == ':' || cBefore == '[' || cBefore == ','))
		{
			cQuote = cChar;	//Only at the start of a value: not in "Don't".
		}
		else if(cChar == '#' && uChar && (sText[uChar - 1] == ' ' || sText[uChar - 1] == '\t'))
		{
			this->uNoted = uLine;
			return String(sText + uChar);
		}
		cBefore = (cChar == ' ') ? cBefore : cChar;
	}
	return String();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Reading.

static bool ReadItem(const DataNode *pItem, const CONTROLTYPE *pType, FormComments *pComments, FormItem *pOut, String *pWhy, uint *pLine);

static bool ReadControls(const DataNode *pControls, FormComments *pComments, FormItem *pOut, String *pWhy, uint *pLine)
{
	if(pControls->Kind() != DATA_OBJECT && !(pControls->Kind() == DATA_VALUE && !pControls->Text()))
	{
		return Mistake(WORD_CONTROLS " needs the names of the controls below it, like \"OkButton:\".", pControls->Line(), pWhy, pLine);
	}
	for(const DataNode *pNode = pControls->First(); pNode; pNode = pNode->Next())
	{
		FormItem Item;
		Item.Name = pNode->Name();
		Item.uLine = pNode->Line();
		Item.Comment = pComments->Above(Item.uLine);
		Item.Note = pComments->Behind(Item.uLine);
		const DataNode *pName = pNode->Child(WORD_TYPE);
		if(pNode->Kind() != DATA_OBJECT || !pName || pName->Kind() != DATA_VALUE || !pName->Text())
		{
			return Mistake(Item.Name + " needs a type below it, like \"" WORD_TYPE ": Button\".", pNode->Line(), pWhy, pLine);
		}
		Item.Type = pName->Text();
		const CONTROLTYPE *pType = ControlTypes::Find(Item.Type.Text());
		if(!pType && !pNode->Child(WORD_INCLUDE))
		{
			return Mistake(String("There is no control ") + Item.Type + ". One of your own also needs its header: \"" WORD_INCLUDE ": " + Item.Type + ".h\".",
				pName->Line(), pWhy, pLine);
		}
		if(!pType && !CodeFile::IsName(Item.Type.Text()))
		{
			return Mistake(String("\"") + Item.Type + "\" can not be the name of a class.", pName->Line(), pWhy, pLine);
		}
		if(!ReadItem(pNode, pType ? pType : ControlTypes::CustomType(), pComments, &Item, pWhy, pLine))
		{
			return false;
		}
		pOut->Children.Add(Item);
	}
	return true;
}

//The form, or a control with its properties.
static bool ReadItem(const DataNode *pItem, const CONTROLTYPE *pType, FormComments *pComments, FormItem *pOut, String *pWhy, uint *pLine)
{
	const bool bForm = pType == ControlTypes::FormType();
	StringSet Names;
	for(const DataNode *pNode = pItem->First(); pNode; pNode = pNode->Next())
	{
		const String Name(pNode->Name());
		if(!Names.Add(Name.Text()))
		{
			return Mistake(Name + " is there twice.", pNode->Line(), pWhy, pLine);
		}
		const String Comment = pComments->Above(pNode->Line());
		const String Note = pComments->Behind(pNode->Line());
		if((Name.Is(WORD_TYPE) || Name.Is(WORD_INCLUDE)) && !bForm)
		{
			pOut->Comment += Comment + (Note.IsEmpty() ? String() : Note + "\n");
		}
		if(Name.Is(WORD_TYPE) && !bForm)
		{
			continue;
		}
		if(Name.Is(WORD_INCLUDE) && !bForm)
		{
			if(pNode->Kind() != DATA_VALUE || !pNode->Text())
			{
				return Mistake(WORD_INCLUDE " needs the name of a header.", pNode->Line(), pWhy, pLine);
			}
			pOut->Include = CodeFile::Replaced(pNode->Text(), '\\', '/');
			continue;
		}
		if(Name.Is(WORD_CONTROLS))
		{
			if(!pType->bContainer)
			{
				return Mistake(String("No controls can be in a ") + pOut->Type + ", only in a form and in a Panel.", pNode->Line(), pWhy, pLine);
			}
			pOut->ControlsComment = Comment + (Note.IsEmpty() ? String() : Note + "\n");
			if(!ReadControls(pNode, pComments, pOut, pWhy, pLine))
			{
				return false;
			}
			continue;
		}
		const PROPERTYTYPE *pProperty = ControlTypes::FindProperty(pType, Name.Text());
		if(!pProperty && !ControlTypes::HasEvent(pType, Name.Text()))
		{
			return Mistake((bForm ? String("A form") : pOut->Type) + " has no property and no event \"" + Name + "\".", pNode->Line(), pWhy, pLine);
		}
		FormProperty Property;
		Property.Name = Name;
		Property.uLine = pNode->Line();
		Property.Comment = Comment;
		Property.Note = Note;
		if(pNode->Kind() == DATA_VALUE)
		{
			Property.Value = pNode->Text() ? pNode->Text() : "";
		}
		else{
			List<String> Parts;
			for(const DataNode *pPart = pNode->First(); pPart; pPart = pPart->Next())
			{
				if(pNode->Kind() != DATA_LIST || pPart->Kind() != DATA_VALUE)
				{
					return Mistake(Name + " needs a value, or a list like [One, Two].", pNode->Line(), pWhy, pLine);
				}
				Parts.Add(String(pPart->Text() ? pPart->Text() : ""));
			}
			Property.Value = FormFile::Joined(Parts, (pProperty && pProperty->eKind == PROPERTY_LINES) ? "\n" : ", ");
		}
		if(!Property.Value.IsEmpty())
		{
			pOut->Properties.Add(Property);
		}
	}
	return true;
}

bool FormFile::Load(const String &Path, String *pWhy, uint *pLine)
{
	*pLine = 0;
	String Text;
	if(!CodeFile::Read(Path, &Text))
	{
		*pWhy = Path + " could not be read: " + FileSystem::LastErrorText() + ".";
		return false;
	}
	return this->Parse(Path, Text, pWhy, pLine);
}

bool FormFile::Parse(const String &Path, const String &Text, String *pWhy, uint *pLine)
{
	*pLine = 0;
	this->Start(Path);
	this->Comments = CodeFile::CommentsOf(Text);
	DataDocument Document;
	if(!Document.Parse(Text.Text(), Text.Length(), DATA_FORMAT_YAML))
	{
		return Mistake(String(Document.ErrorText()) + ".", Document.ErrorLine(), pWhy, pLine);
	}
	const DataNode *pRoot = Document.Root();
	if(pRoot && pRoot->First() ? pRoot->Kind() != DATA_OBJECT || !pRoot->First()->Name()[0] : pRoot && pRoot->Text())
	{
		return Mistake("A form needs properties, like \"Text: Hello\".", 1, pWhy, pLine);
	}
	uint uFirst = 0;
	for(const char *sText = this->Comments.Text(); *sText; sText++)
	{
		uFirst += (*sText == '\n') ? 1 : 0;
	}
	FormComments Comments(Text, uFirst);
	if(pRoot && !ReadItem(pRoot, ControlTypes::FormType(), &Comments, &this->Form, pWhy, pLine))
	{
		return false;
	}
	this->Ending = Comments.Rest();
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Saving.

static String CommentLines(const String &Comment, const String &Indent)
{
	String Out;
	String Line;
	for(const char *sText = Comment.Text(); *sText; sText++)
	{
		if(*sText == '\n')
		{
			Out += Line.IsEmpty() ? String("\r\n") : Indent + Line + "\r\n";
			Line = String();
		}
		else{
			Line += *sText;
		}
	}
	return Out;
}

static String Noted(const String &Note)
{
	return (Note.IsEmpty() ? String() : String("  ") + Note) + "\r\n";
}

static void WriteItem(const FormItem &Item, const CONTROLTYPE *pType, const String &Indent, String *pText)
{
	for(uint uProperty = 0; uProperty < Item.Properties.Count(); uProperty++)
	{
		const FormProperty &Property = Item.Properties[uProperty];
		const PROPERTYTYPE *pProperty = ControlTypes::FindProperty(pType, Property.Name.Text());
		String Value = Property.Value;
		if(pProperty && (pProperty->eKind == PROPERTY_TEXT || pProperty->eKind == PROPERTY_CHARACTER))
		{
			Value = CodeFile::Quote(Value);
		}
		else if(pProperty && pProperty->eKind == PROPERTY_LINES)
		{
			List<String> Parts = FormFile::PartsOf(Value, PROPERTY_LINES);
			for(uint uPart = 0; uPart < Parts.Count(); uPart++)
			{
				Parts[uPart] = CodeFile::Quote(Parts[uPart]);
			}
			Value = String("[") + FormFile::Joined(Parts, ", ") + "]";
		}
		else if(pProperty && (pProperty->eKind == PROPERTY_PAIR || pProperty->eKind == PROPERTY_FLAGS))
		{
			Value = String("[") + Value + "]";
		}
		*pText += CommentLines(Property.Comment, Indent) + Indent + Property.Name + ": " + Value + Noted(Property.Note);
	}
	*pText += CommentLines(Item.ControlsComment, Indent) + (Item.Children.Count() ? Indent + WORD_CONTROLS ":\r\n" : String());
	for(uint uChild = 0; uChild < Item.Children.Count(); uChild++)
	{
		const FormItem &Child = Item.Children[uChild];
		*pText += CommentLines(Child.Comment, Indent + "  ") + Indent + "  " + Child.Name + ":" + Noted(Child.Note);
		*pText += Indent + "    " WORD_TYPE ": " + Child.Type + "\r\n";
		*pText += Child.Include.IsEmpty() ? String() : Indent + "    " WORD_INCLUDE ": " + CodeFile::Quote(Child.Include) + "\r\n";
		WriteItem(Child, FormFile::TypeOf(Child), Indent + "    ", pText);
	}
}

String FormFile::Text(void) const
{
	String Text(this->Comments);
	WriteItem(this->Form, ControlTypes::FormType(), String(), &Text);
	return Text + CommentLines(this->Ending, String());
}

bool FormFile::Save(String *pWhy) const
{
	return CodeFile::Write(this->Path, this->Text(), pWhy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The code.

//Makes the code of one form.
class FormGenerator {
public:
	FormGenerator(const FormFile *pForm, const String &Resources) { this->pForm = pForm; this->Resources = Resources; this->bResources = false; }
	bool Run(String *pWhy, uint *pLine);
	String Header(void) const;
	String Source(void) const;

private:
	bool Fail(const String &Text, uint uAtLine);						//Always false.
	bool AddNames(const FormItem &Parent);								//Of all controls: a property can use one that comes later.
	bool AddItem(const FormItem &Item, const CONTROLTYPE *pType, const String &Object, const String &Parent);
	bool AddProperty(const FormItem &Item, const PROPERTYTYPE *pType, const FormProperty &Property, const String &Object);
	bool AddHandler(const FormItem &Item, const FormProperty &Property, const String &Object);
	bool Argument(const PROPERTYTYPE *pType, const FormProperty &Property, String *pOut);	//As C++, after it was checked.

	const FormFile *pForm;
	String Resources;
	ResourceFile Images;
	bool bResources;			//They are used, and Images has them.
	StringSet Names;			//Of the controls.
	StringSet Includes;
	StringSet Handlers;
	String Members;
	String Constructed;			//Before the {.
	String Body;
	String Ending;				//The events, after all values: a value can raise one, and the class of the application is not there yet.
	String Why;
	uint uLine;
};

bool FormGenerator::Fail(const String &Text, uint uAtLine)
{
	this->Why = Text;
	this->uLine = uAtLine;
	return false;
}

bool FormGenerator::AddNames(const FormItem &Parent)
{
	for(uint uChild = 0; uChild < Parent.Children.Count(); uChild++)
	{
		const FormItem &Item = Parent.Children[uChild];
		String Reason;
		if(!this->pForm->CheckName(Item.Name, Item.Type, &Reason))
		{
			return this->Fail(Reason, Item.uLine);
		}
		if(!this->Names.Add(Item.Name.Text()))
		{
			return this->Fail(String("There are two controls ") + Item.Name + ".", Item.uLine);
		}
		if(!this->AddNames(Item))
		{
			return false;
		}
	}
	return true;
}

bool FormGenerator::Argument(const PROPERTYTYPE *pType, const FormProperty &Property, String *pOut)
{
	const String &Value = Property.Value;
	const String Name = Property.Name + " ";
	String Reason;
	if(!FormFile::CheckValue(pType, Value, &Reason))
	{
		return this->Fail(Reason, Property.uLine);
	}
	*pOut = Value;
	switch(pType->eKind)
	{
		case PROPERTY_TEXT:
			*pOut = CodeFile::Quote(Value, true);
			return true;
		case PROPERTY_OPTION:
		case PROPERTY_FLAGS:
		{
			List<String> Parts = FormFile::PartsOf(Value, pType->eKind);
			for(uint uPart = 0; uPart < Parts.Count(); uPart++)
			{
				Parts[uPart] = ControlTypes::OptionConstant(pType, Parts[uPart].Text());
			}
			*pOut = FormFile::Joined(Parts, " | ");
			return true;
		}
		case PROPERTY_CHARACTER:
			*pOut = Value.Is("'") ? String("'\\''") : Value.Is("\\") ? String("'\\\\'") : String("'") + Value + "'";
			return true;
		case PROPERTY_CONTROL:
			*pOut = String("&this->") + Value;
			return this->pForm->Find(Value.Text()) || this->Fail(Name + "needs the name of a control of this form. There is no " + Value + ".", Property.uLine);
		case PROPERTY_IMAGE:
		{
			if(this->Resources.IsEmpty())
			{
				return this->Fail(Name + "needs an image of " RESOURCES_FILE ", but the project has none.", Property.uLine);
			}
			String Ignored;
			uint uIgnored = 0;
			if(!this->bResources && !this->Images.Load(this->Resources, &Ignored, &uIgnored))
			{
				return this->Fail(String(RESOURCES_FILE ", which has the images, can not be used: ") + Ignored, Property.uLine);
			}
			this->bResources = true;
			for(uint uItem = 0; uItem < this->Images.Items.Count(); uItem++)
			{
				if(this->Images.Items[uItem].eKind == RESOURCE_IMAGE && this->Images.Items[uItem].Name.Is(Value.Text()))
				{
					*pOut = String("Resources::") + Value + ".GetImage()";
					return true;
				}
			}
			return this->Fail(String("There is no image ") + Value + " in " RESOURCES_FILE ".", Property.uLine);
		}
		default:
			return true;
	}
}

bool FormGenerator::AddProperty(const FormItem &Item, const PROPERTYTYPE *pType, const FormProperty &Property, const String &Object)
{
	if(pType->eKind == PROPERTY_LINES)
	{
		const List<String> Lines = FormFile::PartsOf(Property.Value, PROPERTY_LINES);
		for(uint uItem = 0; uItem < Lines.Count(); uItem++)
		{
			this->Body += String("\t") + Object + "Add(" + CodeFile::Quote(Lines[uItem], true) + ");\r\n";
		}
		return true;
	}
	String Value;
	if(!this->Argument(pType, Property, &Value))
	{
		return false;
	}
	if(pType->eKind == PROPERTY_CONSTRUCTOR)
	{
		this->Constructed += (this->Constructed.IsEmpty() ? String("\r\n\t: ") : String(", ")) + Item.Name + "(" + Value + ")";
		return true;
	}
	if(pType->eKind == PROPERTY_START)
	{
		this->Ending += Value.Is("true") ? String("\t") + Object + "Start();\r\n" : String();
		return true;
	}
	//Both at once, at the place of the first one.
	const FormProperty *pLocation = Item.Find("Location");
	const FormProperty *pSize = Item.Find("Size");
	const bool bLocation = strcmp(pType->sName, "Location") == 0;
	const bool bSize = strcmp(pType->sName, "Size") == 0;
	if((bLocation || bSize) && pLocation && pSize)
	{
		this->Body += bLocation ? String("\t") + Object + "SetBounds(" + Value + ", " + pSize->Value + ");\r\n" : String();
		return true;
	}
	this->Body += String("\t") + Object + "Set" + pType->sName + "(" + Value + ");\r\n";
	return true;
}

bool FormGenerator::AddHandler(const FormItem &Item, const FormProperty &Property, const String &Object)
{
	const char *sHandler = Property.Value.Text();
	String Reason;
	if(!this->pForm->CheckHandler(Property.Value, Property.Name, &Reason))
	{
		return this->Fail(Reason, Property.uLine);
	}
	(void)this->Handlers.Add(sHandler);
	this->Ending += String("\t") + Object + Property.Name + ".Add(this, &" + this->pForm->ClassName() + FORM_DESIGN "::" + sHandler + ");\r\n";
	return true;
}

//Object: how its functions are called, "this->" for the form. Parent: the same for what it is on, empty for the form.
bool FormGenerator::AddItem(const FormItem &Item, const CONTROLTYPE *pType, const String &Object, const String &Parent)
{
	if(!Item.Include.IsEmpty())
	{
		(void)this->Includes.Add(Item.Include.Text());
	}
	const List<const PROPERTYTYPE *> Properties = ControlTypes::Properties(pType);
	for(uint uProperty = 0; uProperty < Properties.Count(); uProperty++)
	{
		const FormProperty *pProperty = Item.Find(Properties[uProperty]->sName);
		if(pProperty && Properties[uProperty]->eKind != PROPERTY_CONTROL && !this->AddProperty(Item, Properties[uProperty], *pProperty, Object))
		{
			return false;
		}
	}
	if(!Parent.IsEmpty() && pType->bVisible)
	{
		this->Body += String("\t") + Parent + "Add(&this->" + Item.Name + ");\r\n";
	}
	for(uint uChild = 0; uChild < Item.Children.Count(); uChild++)
	{
		const FormItem &Child = Item.Children[uChild];
		this->Members += String("\t") + Child.Type + " " + Child.Name + ";\r\n";
		this->Body += "\r\n";
		if(!this->AddItem(Child, FormFile::TypeOf(Child), String("this->") + Child.Name + ".", Object))
		{
			return false;
		}
	}
	bool bFirst = true;
	for(uint uProperty = 0; uProperty < Properties.Count(); uProperty++)
	{
		const FormProperty *pProperty = Item.Find(Properties[uProperty]->sName);
		if(pProperty && Properties[uProperty]->eKind == PROPERTY_CONTROL)
		{
			this->Body += bFirst ? "\r\n" : "";
			bFirst = false;
			if(!this->AddProperty(Item, Properties[uProperty], *pProperty, Object))
			{
				return false;
			}
		}
	}
	for(uint uProperty = 0; uProperty < Item.Properties.Count(); uProperty++)
	{
		const FormProperty &Property = Item.Properties[uProperty];
		if(ControlTypes::HasEvent(pType, Property.Name.Text()) && !this->AddHandler(Item, Property, Object))
		{
			return false;
		}
	}
	return true;
}

bool FormGenerator::Run(String *pWhy, uint *pLine)
{
	const String Class = this->pForm->ClassName();
	bool bOK = (CodeFile::IsName(Class.Text()) && !ControlTypes::Find(Class.Text()) && !ControlTypes::IsReserved(Class.Text()))
		|| this->Fail(String("The file can not be named ") + Class + FORM_EXTENSION ": that is the name of the class too, like MainForm.", 0);
	bOK = bOK && this->AddNames(this->pForm->Form) && this->AddItem(this->pForm->Form, ControlTypes::FormType(), "this->", String());
	if(!bOK)
	{
		*pWhy = this->Why;
		*pLine = this->uLine;
	}
	return bOK;
}

static String NoteOf(const FormFile *pForm)
{
	return String(CODEFILE_LINE "/*\r\n    Made from ") + Files::Name(pForm->Path) + " by Visual Dev: do not change it here. See Documentation/Guide/Forms.md.\r\n*/\r\n" CODEFILE_LINE;
}

String FormGenerator::Header(void) const
{
	const String Class = this->pForm->ClassName();
	String Guard("_");
	for(const char *sName = Class.Text(); *sName; sName++)
	{
		Guard += ToUpper(*sName);
	}
	Guard += "DESIGN_H_";
	String Text = String(CODEFILE_LINE "#ifndef ") + Guard + "\r\n#define " + Guard + "\r\n" + NoteOf(this->pForm);
	Text += "\r\n#include <TediOS/API.h>\r\n#include <TediOS/Forms/Forms.h>\r\n";
	for(uint uInclude = 0; uInclude < this->Includes.Count(); uInclude++)
	{
		Text += String("#include \"") + this->Includes.Text(uInclude) + "\"\r\n";
	}
	Text += String("\r\n" CODEFILE_LINE "\r\n//") + Class + " inherits from it" + (this->Handlers.Count() ? ", and has these functions" : "") + ".\r\n";
	Text += String("class ") + Class + FORM_DESIGN " : public Form {\r\nprotected:\r\n\t" + Class + FORM_DESIGN "(void);\r\n";
	Text += this->Handlers.Count() ? "\r\n" : "";
	for(uint uHandler = 0; uHandler < this->Handlers.Count(); uHandler++)
	{
		Text += String("\tvirtual void ") + this->Handlers.Text(uHandler) + "(Component *pSender) = 0;\r\n";
	}
	Text += this->Members.IsEmpty() ? String() : String("\r\n") + this->Members;
	return Text + "};\r\n\r\n" CODEFILE_LINE "#endif\r\n";
}

String FormGenerator::Source(void) const
{
	const String Class = this->pForm->ClassName();
	String Text = NoteOf(this->pForm) + "\r\n#include \"" + Class + FORM_DESIGN ".h\"\r\n";
	if(this->bResources)
	{
		const String Header = Files::Relative(Files::Directory(this->pForm->Path), Files::Directory(this->Resources) + "\\" RESOURCES_NAME ".h");
		Text += String("#include \"") + CodeFile::Replaced(Header, '\\', '/') + "\"\r\n";
	}
	Text += String("\r\n" CODEFILE_LINE "\r\n") + Class + FORM_DESIGN "::" + Class + FORM_DESIGN "(void)" + this->Constructed + "\r\n{\r\n" + this->Body;
	Text += this->Ending.IsEmpty() ? String() : String("\r\n") + this->Ending;
	return Text + "}\r\n\r\n" CODEFILE_LINE;
}

bool FormFile::Generate(const String &Resources, String *pWhy, uint *pLine) const
{
	*pLine = 0;
	FormGenerator Generator(this, Resources);
	return Generator.Run(pWhy, pLine) && CodeFile::Write(this->HeaderPath(), Generator.Header(), pWhy)
		&& CodeFile::Write(this->SourcePath(), Generator.Source(), pWhy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
