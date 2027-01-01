////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_PROJECTBUILDER_H_
#define _VDBUILD_PROJECTBUILDER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ProjectBuilder: compiles and links one project, in the configuration that is selected in it. SolutionBuilder says when:

            const List<Job *> Changed = Builder.Prepare(&State);
            for(...) Builder.Compile(Changed[uJob]);			//Any number of them at the same time.
            if(Builder.IsReady()) Builder.Link();				//Only when what it uses is linked.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Job.h"
#include "Common/BuildTools/ObjectState.h"
#include "Common/CodeTools/Project.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

enum BUILDRESULT {
	BUILDRESULT_WAITING = 0,
	BUILDRESULT_SUCCEEDED,
	BUILDRESULT_FAILED,
	BUILDRESULT_CURRENT,		//Nothing had to be done.
	BUILDRESULT_SKIPPED,		//Something that it uses has failed.
	BUILDRESULT_COUNT
};

class ProjectBuilder {
public:
	ProjectBuilder(const Project *pProject, uint uNumber);	//The number is at the start of each line that it prints, 0 for none.
	~ProjectBuilder(void);
	//It uses the library of another project. pBuilder: when that is built too, otherwise NULL.
	void Use(const Project *pOther, const ProjectBuilder *pBuilder);

	void Clean(bool bOnly);				//Deletes what this project makes. bOnly: that is all there is to do.
	List<Job *> Prepare(ObjectState *pState);	//What has to be compiled. The jobs are not owned.
	void Compile(Job *pJob);
	bool IsReady(void);					//It can be linked now. When it never can, it gets its result.
	void Link(void);
	BUILDRESULT Result(void) const { return this->eResult; }

	bool CompileFile(const String &Relative);	//Only this one, whether it has changed or not. False if there were errors.

private:
	ProjectBuilder(const ProjectBuilder &);
	ProjectBuilder &operator=(const ProjectBuilder &);

	bool AddJobs(bool bGenerate);			//One for each file that can be compiled. bGenerate: also makes the source of the resources and forms.
	void AddJob(const String &Source, FILEKIND eKind);
	bool AddMade(const String &Relative, bool bGenerate);	//The source that is made from a form or Resources.yaml. False if there is a mistake in it.
	bool MakeLibraryCode(void);				//The source that is made from the forms and resources of the libraries of TightOS.
	String ObjectPath(const String &Source) const;
	String CompilerOptions(FILEKIND eKind) const;
	bool RunLinker(void);					//False if it has failed.
	String LinkState(const Job *pLink) const;	//What the output is made of. It is linked again when this is different.
	void CopyLibraries(void);				//Next to the output: that is where an application finds them.
	bool ReplaceOutput(void);				//False, with a message, if it can not be written, because it runs.

	void Start(void);						//The title, before the first thing that it prints.
	void Print(const String &Text);			//Each line with the number, and with complete paths of files. Also counts errors and warnings in it.
	String WithFullPath(const String &Line) const;
	void Finish(BUILDRESULT eResult);

	const Project *pProject;
	uint uNumber;
	String Directory;
	String ObjectsDirectory;
	String Output;
	String LinkStatePath;
	String Compilers[FILEKIND_HEADER];		//By FILEKIND, looked up when it is needed.
	bool bCpp;								//At least one file is C++.
	bool bVersioned;						//A Resources.yaml has a version. Set by AddJobs(true).
	bool bStarted;
	bool bWorked;							//Something was compiled or linked.
	List<Job *> Jobs;
	List<const Project *> Used;
	List<const ProjectBuilder *> UsedBuilders;	//NULL for one that is not built now.
	uint uErrors;
	uint uWarnings;
	BUILDRESULT eResult;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
