////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_NEWPROJECTFORM_H_
#define _VISUALDEV_NEWPROJECTFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    NewProjectForm: makes the directory of a new project, from one of the directory Templates, next to the application. It can also make a solution for it,
        or only a solution:

            C:\Projects\Tools\Tools.vdsln, C:\Projects\Tools\Hello\Hello.vdproj, C:\Projects\Tools\Hello\Source\Main.cpp
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/CodeTools/Solution.h"
#include "NewProjectFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//A directory of Templates.
typedef struct _tag_Project_Template {
	String Path;
	String Title;
	String Description;
	int iOrder;			//In the list.
} PROJECTTEMPLATE;

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class NewProjectForm : public NewProjectFormDesign {
public:
	NewProjectForm(const char *sLocation, bool bOpen, bool bAdd);	//bOpen: there is a solution, bAdd: the project usually goes there.
	//After DIALOG_OK.
	bool IsForSolution(void) const { return this->bForSolution; }	//The project is for the one that is open: nobody has added it yet.
	const String &Created(void) const { return this->Result; }		//The .vdproj file.
	const String &CreatedSolution(void) const { return this->NewSolution; }

private:
	void LoadTemplates(void);
	void OnTemplate(Component *pSender);
	void OnName(Component *pSender);
	void OnSolutionName(Component *pSender);
	void OnFor(Component *pSender);
	bool IsBlank(void);				//Only a solution, without a project.
	bool CheckName(TextBox *pBox);	//False after a message.
	bool CopyTree(const String &From, const String &To, const String &Name, String *pWhy);
	bool CreateSolution(const String &Path, const String &First, String *pWhy);	//First: its project, can be empty.
	void OnOk(Component *pSender);
	bool CopyFile(const String &From, const String &To, const String &Name, String *pWhy);
	bool Create(const String &Template, const String &Directory, const String &Name, String *pWhy);

	List<PROJECTTEMPLATE> Found;
	String Result;
	String NewSolution;
	bool bOpen;
	bool bForSolution;
	bool bOwnName;				//The name of the solution was typed, it does not follow that of the project.
	bool bFilling;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
