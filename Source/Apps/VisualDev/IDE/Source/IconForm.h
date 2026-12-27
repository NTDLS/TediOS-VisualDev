////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_ICONFORM_H_
#define _VISUALDEV_ICONFORM_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    IconForm: an icon for a form, a control or the application.
    The project gets a copy of its own, in the directory Icons beside the file that uses it: an application does not need the icons of the system.
        The list has those that are there already, and then those of System\Icons, to copy from.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"
#include "IconFormDesign.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class IconForm : public IconFormDesign {
public:
	//Directory: of the .form file or Resources.yaml. Value: the icon now, as in that file. bLarge: also the one of 32 pixels, for the application.
	IconForm(const String &Directory, const String &Value, bool bLarge = false);
	virtual ~IconForm(void);
	const String &Chosen(void) const { return this->Paths[0]; }			//After DIALOG_OK, like "Icons/Save_16.png". The file is there.
	const List<String> &All(void) const { return this->Paths; }			//With the large one.

	static String NameOf(const String &Path);							//"Save" of "Icons/Save_16.png".

private:
	typedef struct _tag_Icon_Choice { String Name; String File; const Image *pImage; } ICONCHOICE;

	void AddOwn(void);
	void AddSystem(void);
	void Fill(int iSelect);					//-1 for none of them.
	int Selected(void);						//In Icons, -1 without one.
	bool Take(const String &File);
	void OnFilter(Component *pSender);
	void OnActivated(Component *pSender);
	void OnBrowse(Component *pSender);
	void OnOk(Component *pSender);

	String Directory;
	bool bLarge;
	List<ICONCHOICE> Icons;					//All of them. Those of the project are the first ones.
	List<Image *> Own;						//The pictures of those of the project.
	List<String> Paths;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
