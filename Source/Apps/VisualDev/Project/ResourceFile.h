////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCEFILE_H_
#define _VISUALDEV_RESOURCEFILE_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourceFile: what is compiled into an application besides its code, in the file Resources.yaml of a project. See Documentation/Guide/Resources.md:

            icon: [../Images/Hello_16.png, ../Images/Hello_32.png]
            images:
              Open: ../Images/Open.png
            files:
              Help: Help.txt
            strings:
              Welcome: "Hello!"

    Generate() makes Resources.h and Resources.cpp next to it, which have all of it by its name. The compiler reads the files itself (#embed), so it
        also knows when one has changed. Visual Dev and vdbuild both use this.

    Paths are from the directory of the file. In the file they have "/", in memory "\".
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"
#include "Project.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define RESOURCES_NAME		"Resources"
#define RESOURCES_FILE		RESOURCES_NAME ".yaml"

enum RESOURCEKIND {
	RESOURCE_IMAGE = 0,
	RESOURCE_FILE,
	RESOURCE_STRING,
	RESOURCE_COUNT
};

class ResourceItem {
public:
	ResourceItem(void) { this->eKind = RESOURCE_IMAGE; this->uLine = 0; }
	RESOURCEKIND eKind;
	String Name;
	String Value;				//The path, or the text.
	uint uLine;					//Where it was in the file.
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class ResourceFile {
public:
	//False with the reason, a whole sentence. *pLine is the line of the mistake, 0 when it has none.
	bool Load(const String &Path, String *pWhy, uint *pLine);
	bool Save(String *pWhy) const;							//Without comments, except those at the start.
	bool Generate(String *pWhy, uint *pLine) const;			//Only writes what is different. Also looks whether all files are there.
	void Start(const String &Path);							//Empty, for a new file.

	static bool IsResourceFile(const String &Path);			//By its name.
	static String FindIn(const Project &Work);				//The path of the one that the project has, empty without one.
	static String NameFor(const String &Path);				//One made from the name of a file: "Open file_16.png" is OpenFile.
	bool HasName(const char *sName) const;

	String FullPath(const String &Relative) const;
	String HeaderPath(void) const;
	String SourcePath(void) const;

	String Path;
	List<String> Icons;			//PNG files, one for each size.
	List<ResourceItem> Items;

private:
	bool Check(String *pWhy, uint *pLine) const;
	String Comments;			//At the start of the file.
	uint uIconLine;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
