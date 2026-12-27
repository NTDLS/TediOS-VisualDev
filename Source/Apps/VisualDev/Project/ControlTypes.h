////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CONTROLTYPES_H_
#define _VISUALDEV_CONTROLTYPES_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ControlTypes: the controls that a .form file can have, with their properties and events. The names are those of the Forms library: the
        property "ReadOnly" is SetReadOnly(), and an event is a member with that name. A new control or property only needs a line here.

    Some controls have parts, which are no controls themselves: the items of a menu, the buttons of a ToolBar, the panels of a StatusBar and the
        columns of a list. They have a name, properties and events too.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//What a value is in the file, and in the code.
enum PROPERTYKIND {
	PROPERTY_TEXT = 0,		//SetText("Hello")
	PROPERTY_LINES,			//[One, Two]: Add("One"), Add("Two")
	PROPERTY_NUMBER,
	PROPERTY_PAIR,			//[20, 60]
	PROPERTY_BOOL,			//true or false
	PROPERTY_COLOR,			//0xE0E0E0 or COLOR_CONTENT
	PROPERTY_OPTION,		//One of sOptions.
	PROPERTY_FLAGS,			//Any of sOptions: [Left, Right]
	PROPERTY_CHARACTER,
	PROPERTY_IMAGE,			//The name of one in Resources.yaml.
	PROPERTY_ICON,			//The name of one in System\Icons.
	PROPERTY_SHORTCUT,		//Ctrl+S
	PROPERTY_CONTROL,		//The name of one on this form. sOptions is the type that it needs.
	PROPERTY_CONSTRUCTOR,	//true or false, for the constructor.
	PROPERTY_START			//true: Start()
};

typedef struct _tag_Property_Type {
	const char *sName;		//NULL after the last one.
	PROPERTYKIND eKind;
	const char *sOptions;	//The name and constant of each one: "None PANELBORDER_NONE Line PANELBORDER_LINE". NULL without any.
	const char *sDefault;	//What the control has by itself, as in the file. NULL if that is nothing, or not always the same.
} PROPERTYTYPE;

typedef struct _tag_Control_Type {
	const char *sName;
	const PROPERTYTYPE *pProperties;	//Its own, in the order in which the code sets them.
	const char *sEvents;				//Its own: "Changed Chosen".
	bool bContainer;					//Other controls can be in it.
	bool bVisible;						//False for a Timer: it has no place on the form, and nothing that all controls have.
	const char *sWithout;				//What it does not have of that, because the form decides it: "Location Size". NULL if it has all.
	const char *sParts;					//What its parts are called in the file: "Items". NULL if it has none.
	const char *sPart;					//The type of each one, see FindPart().
	bool bSeparators;					//Between them.
	uint uMaxParts;						//0 if any number can be there.
} CONTROLTYPE;

#define TYPE_SEPARATOR		"Separator"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace ControlTypes {
	uint Count(void);
	const CONTROLTYPE *At(uint uIndex);			//Those that can be on a form.
	const CONTROLTYPE *Find(const char *sName);	//NULL if there is none.
	const CONTROLTYPE *FindPart(const char *sName);	//The same for a part, like "MenuItem" or TYPE_SEPARATOR.
	const CONTROLTYPE *FormType(void);			//The form itself.
	const CONTROLTYPE *CustomType(void);		//A control of the application: only what all controls have.

	//Also what all controls have, in the order in which the code sets them.
	List<const PROPERTYTYPE *> Properties(const CONTROLTYPE *pType);
	List<String> Events(const CONTROLTYPE *pType);
	const PROPERTYTYPE *FindProperty(const CONTROLTYPE *pType, const char *sName);	//NULL if it has none.
	bool HasEvent(const CONTROLTYPE *pType, const char *sName);

	List<String> OptionNames(const PROPERTYTYPE *pProperty);
	String OptionConstant(const PROPERTYTYPE *pProperty, const char *sName);	//Empty if it is none of them.
	bool IsColorName(const char *sName);		//COLOR_CONTENT and so on.
	bool ReadShortcut(const String &Text, String *pName, String *pCode);	//"ctrl+s" is "Ctrl+S", and "KEY_S, KEYMOD_CTRL" in the code. False if it is none.
	bool IsReserved(const char *sName);			//A form has a member with that name already.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
