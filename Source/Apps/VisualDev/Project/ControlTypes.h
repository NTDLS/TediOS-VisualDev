////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CONTROLTYPES_H_
#define _VISUALDEV_CONTROLTYPES_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ControlTypes: the controls that a .form file can have, with their properties and events. The names are those of the Forms library: the
        property "ReadOnly" is SetReadOnly(), and an event is a member with that name. A new control or property only needs a line here.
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
	PROPERTY_CONTROL,		//The name of one on this form.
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
} CONTROLTYPE;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace ControlTypes {
	uint Count(void);
	const CONTROLTYPE *At(uint uIndex);			//Those that can be on a form.
	const CONTROLTYPE *Find(const char *sName);	//NULL if there is none.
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
	bool IsReserved(const char *sName);			//A form has a member with that name already.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
