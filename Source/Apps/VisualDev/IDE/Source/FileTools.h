////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_FILETOOLS_H_
#define _VISUALDEV_FILETOOLS_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    FileTools: files as text and directories, with the reason when something fails. Those of ApplicationBuilder end the application then.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define ICONS_DIRECTORY		"Icons"		//Of a project, beside its forms.

namespace FileTools {
	bool ReadText(const String &Path, String *pOut, String *pWhy);
	bool WriteText(const String &Path, const String &Text, String *pWhy);
	bool CopyFile(const String &From, const String &To, String *pWhy);	//Not if both are the same already.
	bool IsSameFile(const String &First, const String &Second);	//The same bytes, for files that are not large. False if one can not be read.
	bool MakeDirectory(const String &Path, String *pWhy);		//Also those that it is in.
	void ListDirectory(const String &Path, bool bDirectories, List<String> *pOut);	//Adds the names of the files or directories in it, sorted.

	//What a project uses, for its file: pPath is from Directory, like "Icons/Save_16.png". An icon that is not below Directory is copied to its Icons:
	//	the project does not need the original any more.
	bool TakeIcon(const String &File, const String &Directory, String *pPath, String *pWhy);
	bool TakeFile(const String &File, const String &Directory, String *pPath, String *pWhy);	//The same for a .png file. Others stay where they are.
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
