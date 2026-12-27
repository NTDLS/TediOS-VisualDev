////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DESIGNCONTROLS_H_
#define _VISUALDEV_DESIGNCONTROLS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    DesignControls: the controls of a form in the designer. They are the real ones of the Forms library, with the values of the .form file.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "Common/FormFiles/FormFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

namespace DesignControls {
	//Without its properties, for the caller to delete. NULL if it can not be seen, like a Timer. A control of the application is a box with its name.
	Control *Create(const FormItem &Item);
	//Nothing when the value is wrong. pImage is for PROPERTY_IMAGE and PROPERTY_ICON, and has to stay.
	void Set(Control *pControl, const FormItem &Item, const PROPERTYTYPE *pType, const String &Value, Image *pImage);

	//Displays its parts in it. Images: of each one, NULL without one.
	void AddParts(Control *pControl, const FormItem &Item, const List<const Image *> &Images);

	//What it is without the property, as in the file. Empty if that is not known.
	String Default(const FormItem &Item, const PROPERTYTYPE *pType);
	uint ColorOf(const String &Value);							//0xE0E0E0 or COLOR_CONTENT, as a COLOR_* or a color.
	List<String> ColorNames(void);								//Of the theme.
	int Number(const String &Value, uint uPart = 0);			//Of a number, or one of the two of a pair.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
