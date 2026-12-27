////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_PROJECTBUILDER_H_
#define _VDBUILD_PROJECTBUILDER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ProjectBuilder: compiles the files of a project that have changed, on several CPUs, and links them. The compilers are gcc, g++ and nasm, and the
        application gets the libraries of the SDK that it uses.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Job.h"
#include "Common/CodeTools/Project.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//What to do.
enum BUILDACTION {
	BUILD_CHANGED = 0,
	BUILD_ALL,			//Everything again.
	BUILD_CLEAN,		//Only deletes what was built.
	BUILD_ONE			//Compiles one file, and does not link.
};

class ProjectBuilder {
public:
	ProjectBuilder(const Project *pProject);
	~ProjectBuilder(void);
	bool Run(BUILDACTION eAction, const char *sFile);	//sFile: for BUILD_ONE. False if there were errors.

private:
	ProjectBuilder(const ProjectBuilder &);
	ProjectBuilder &operator=(const ProjectBuilder &);

	bool AddJobs(bool bGenerate);			//One for each file that can be compiled. bGenerate: also makes the source of the resources and forms.
	void AddJob(const String &Source, FILEKIND eKind);
	bool AddResources(const String &Relative, bool bGenerate);	//False if there is a mistake in it.
	bool AddForm(const String &Relative, bool bGenerate);
	bool AddMade(const String &Relative, const String &Source, bool bOK, const String &Why, uint uLine);	//The source that was made from a file.
	String ObjectPath(const String &Source) const;
	String CompilerOptions(FILEKIND eKind) const;
	void Clean(void);
	bool Compile(const List<Job *> &Jobs);
	static void CompileOne(void *pContext, uint uIndex);
	bool Link(void);
	String LinkState(const Job *pLink) const;	//What the output is made of. It is linked again when this is different.
	bool ReplaceOutput(void);				//False, with a message, if it can not be written, because it runs.
	void Count(const String &Text);			//The errors and warnings in it.
	bool Finish(const String &Name);		//The last line. False if there were errors.
	static uint MostJobs(void);

	const Project *pProject;
	String Directory;
	String ObjectsDirectory;
	String Output;
	String LinkStatePath;
	String Compilers[FILEKIND_HEADER];		//By FILEKIND, looked up when it is needed.
	bool bCpp;								//At least one file is C++.
	List<Job *> Jobs;
	uint uErrors;
	uint uWarnings;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
