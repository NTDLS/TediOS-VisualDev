////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PROPERTYPANE_H_
#define _VISUALDEV_PROPERTYPANE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    PropertyPane: the properties and events of what is selected in the forms designer. Gray is what the control has by itself, because the file says nothing.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/Forms/Forms.h"

#include "Common/FormFiles/FormFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormDesigner;

class PropertyPane : public Control {
public:
	virtual const char *TypeName(void) { return "PropertyPane"; }
	PropertyPane(FormDesigner *pOwner);

	void Fill(void);						//Of what is selected now.
	void EditValues(void);					//The keys are for the list from then on.
	EditTarget *Editor(void) { return this->Values.Editor(); }	//The box in which a value is typed, NULL without one.

protected:
	virtual void OnResize(void);

private:
	//A row: a property, or an event.
	typedef struct _tag_Property_Row {
		String Name;
		const PROPERTYTYPE *pType;			//NULL for an event, and for the name of the control.
	} PROPERTYROW;

	void FillObjects(void);
	List<PROPERTYROW> RowsOf(void);			//What all selected controls have.
	void Apply(uint uRow, const String &Value);
	void AddChoice(const char *sText, const String &Value, bool bChecked);
	void OnObject(Component *pSender);
	void OnKind(Component *pSender);
	void OnEdited(Component *pSender);
	void OnButton(Component *pSender);
	void OnChoice(Component *pSender);

	FormDesigner *pOwner;
	ComboBox Objects;
	TabStrip Kinds;							//Properties and events.
	TreeList Values;
	ContextMenu Choices;
	List<String> ChoiceValues;				//Of its items.
	List<PROPERTYROW> Rows;
	List<String> ObjectNames;				//Of the items of Objects. The first one is the form, and empty.
	uint uChoiceRow;
	bool bFilling;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
