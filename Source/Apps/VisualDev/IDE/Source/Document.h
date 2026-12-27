////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_DOCUMENT_H_
#define _VISUALDEV_DOCUMENT_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Document: a file that is open in a tab, with its editor. A form is displayed by a FormDesigner instead, which works on the text of that editor.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "CodeEditor.h"
#include "Options.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class FormDesigner;

class Document {
public:
	Document(void);
	~Document(void);

	bool Load(const char *sPath, String *pWhy);		//Complete path. False with the reason. Also to read it again: the cursor stays.
	bool Save(const char *sPath, String *pWhy);		//It has that path from then on.
	bool ChangedOnDisk(void);						//By another application, since the last Load() or Save().
	void Remember(void);							//As it is on the disk now: ChangedOnDisk() is false until the next change.
	void SetUntitled(const char *sName);
	void SetPath(const String &Path);				//Its file has another name now. What was not saved stays.

	const String &Path(void) const { return this->sPath; }	//Empty when it was never saved.
	const String &Name(void) const { return this->sName; }
	bool IsModified(void) { return this->Editor.IsModified(); }
	uint Changes(void) const { return this->uChanges; }		//Another number after each change of the text.
	//No name, no text: it goes away when a file is opened.
	bool IsUnused(void);

	//The designer of a .form, made by the first call. NULL for other files. It is not on a form yet: add it to the parent of the editor.
	FormDesigner *Designer(void);
	bool IsDesigned(void) const { return this->bDesigned; }	//The designer is displayed, and not the text.
	bool ShowDesign(bool bDesign, String *pWhy, uint *pLine);	//False with the reason and the line if the text has a mistake: then it stays the text.
	void SetShown(bool bShown);						//The editor or the designer, whichever it is.
	void SetArea(int iWidth, int iHeight);
	void Focus(void);

	//For its editor, now and after each change of the language. It has to stay there. They have changed: call it again.
	void SetOptions(const Options *pOptions);

	CodeEditor Editor;
	String ServerPath;		//As CodeCompletion told it to clangd. Empty if it did not.
	uint uToldChanges;		//Changes() at that time.

private:
	Document(const Document &);
	Document &operator=(const Document &);

	void OnChanged(Component *pSender) { this->uChanges++; }
	void SetLanguage(const char *sNew);

	String sPath;
	String sName;
	const Options *pOptions;
	const char *sLanguage;	//Of the editor, NULL for none.
	ui64 uTime;			//When it was changed, see Files::TimeNumber().
	ui64 uSize;
	uint uChanges;
	FormDesigner *pDesigner;
	bool bDesigned;
	bool bShown;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
