////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FORMFILE_H_
#define _VISUALDEV_FORMFILE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FormFile: a form as yaml, like MainForm.form, and the C++ that is made from it: MainFormDesign.h and MainFormDesign.cpp have the class
        MainFormDesign, from which the MainForm of the application inherits.

            Text: Hello
            ClientSize: [300, 120]
            Controls:
              HelloButton:
                Type: Button
                Text: "&Hello"
                Location: [20, 60]
                Click: OnHello
              Menu:
                Type: MainMenu
                Items:
                  FileMenu:
                    Text: "&File"
                    Items:
                      ExitItem:
                        Text: "E&xit"
                        Click: OnExit

        ControlTypes.h says which properties and events there are.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"
#include "ControlTypes.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define FORM_EXTENSION		".form"
#define FORM_DESIGN			"Design"		//At the end of the class and of the files that are made.

//A property with its value, or an event with the function that handles it.
class FormProperty {
public:
	FormProperty(void) { this->uLine = 0; }
	String Name;
	String Value;			//What the file has in [ ] is separated by ", ", but the texts of PROPERTY_LINES by a line break.
	uint uLine;				//Where it was in the file.
	String Comment;			//The lines above it that are a comment or empty, each with a line break.
	String Note;			//The comment behind it, with its #.
};

//The form, one of its controls, or a part of a control, like an item of a menu.
class FormItem {
public:
	FormItem(void) { this->bPart = false; this->uLine = 0; }

	const FormProperty *Find(const char *sProperty) const;	//NULL if it is not set.
	String Value(const char *sProperty) const;				//Empty if it is not set.
	void Set(const char *sProperty, const String &Value);	//An empty value removes it. A new one comes where the table of ControlTypes has it.

	String Name;
	String Type;
	bool bPart;				//The Type is one of ControlTypes::FindPart().
	String Include;			//The header of a control that is not one of the Forms library.
	List<FormProperty> Properties;
	List<FormItem> Children;	//The controls on it in the order of Tab, or its parts.
	uint uLine;
	String Comment;				//As in FormProperty.
	String Note;
	String ControlsComment;		//Above "Controls:", or "Items:" and so on.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormFile {
public:
	//False with the reason, a whole sentence. *pLine is the line of the mistake, 0 when it has none.
	bool Load(const String &Path, String *pWhy, uint *pLine);
	bool Save(String *pWhy) const;
	bool Parse(const String &Path, const String &Text, String *pWhy, uint *pLine);	//Load() without the file.
	String Text(void) const;							//What Save() writes.
	//Resources: the path of Resources.yaml, empty without one. Only writes what is different.
	bool Generate(const String &Resources, String *pWhy, uint *pLine) const;
	void Start(const String &Path);						//Empty, for a new form.

	static bool IsFormFile(const String &Path);			//By its extension.
	String ClassName(void) const;						//Of the application, like "MainForm".
	String HeaderPath(void) const;						//Of what is made.
	String SourcePath(void) const;

	FormItem *Find(const char *sName);					//A control, also one in a Panel, or a part. NULL if there is none.
	const FormItem *Find(const char *sName) const;
	FormItem *ParentOf(const char *sName, uint *pIndex);	//The form, or the Panel, menu and so on that it is in, and its place there. NULL if there is none.
	List<String> Names(void) const;						//Of all controls and parts, each one before those in it.

	static const CONTROLTYPE *TypeOf(const FormItem &Item);	//Also for the form, and CustomType() for what is not one of the Forms library.
	static bool IsDocked(const FormItem &Item);				//The form gives it its place, like the main menu. A ToolBar without a Location and Size is below that.
	//Whether it can be that, false with the reason. Images and controls are only checked by Generate().
	static bool CheckValue(const PROPERTYTYPE *pType, const String &Value, String *pWhy);
	bool CheckName(const String &Name, const String &Type, String *pWhy) const;		//Not whether another control has it.
	bool CheckHandler(const String &Name, const String &Event, String *pWhy) const;

	static List<String> PartsOf(const String &Value, PROPERTYKIND eKind);			//Of a value that is a list.
	static String Joined(const List<String> &Parts, const char *sBetween);

	String Path;
	FormItem Form;

private:
	String Comments;			//At the start of the file.
	String Ending;				//After the last line.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
