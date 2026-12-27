////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_SETTINGSFORM_H_
#define _VISUALDEV_SETTINGSFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SettingsForm: the properties of a project. The first page is for one configuration, the others for all of them.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/CodeTools/Project.h"
#include "SettingsFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class SettingsForm : public SettingsFormDesign {
public:
	SettingsForm(Project *pProject);	//Only changed by OK.

	//"A; B" in a text box is a list in the project.
	static String JoinList(const List<String> &Items);
	static List<String> SplitList(const char *sText, bool bPaths);

private:
	void ShowConfigurations(void);
	void ShowConfiguration(void);		//The page of the chosen one.
	bool TakeConfiguration(void);		//From the page. False after a message, if it is not possible.
	void OnConfiguration(Component *pSender);
	void OnNew(Component *pSender);
	void OnRemove(Component *pSender);
	void OnPage(Component *pSender);
	void OnOk(Component *pSender);

	Project *pProject;
	List<ProjectConfiguration> Configurations;	//Copies, until OK.
	uint uCurrent;				//The one that the page displays.
	bool bFilling;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
