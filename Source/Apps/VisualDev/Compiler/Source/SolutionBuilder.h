////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_SOLUTIONBUILDER_H_
#define _VDBUILD_SOLUTIONBUILDER_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SolutionBuilder: builds the projects of a solution, or some of them. The files of all of them are compiled at the same time, so that small
        projects do not wait for each other. Then they are linked, each after the projects whose libraries it uses.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "ProjectBuilder.h"
#include "Common/CodeTools/Solution.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//What to do.
enum BUILDACTION {
	BUILD_CHANGED = 0,
	BUILD_ALL,			//Everything again.
	BUILD_CLEAN,		//Only deletes what was built.
	BUILD_ONE			//Compiles one file, and does not link.
};

class SolutionBuilder {
public:
	SolutionBuilder(const Solution *pSolution);
	~SolutionBuilder(void);
	void Add(uint uProject);			//Also the projects that it depends on.
	void AddAll(void);
	bool Run(BUILDACTION eAction);		//False if one of them has an error.
	bool Compile(const String &Path);	//Only this file.

private:
	SolutionBuilder(const SolutionBuilder &);
	SolutionBuilder &operator=(const SolutionBuilder &);

	void MakeBuilders(void);			//One for each project that was added, in the order in which they are built.
	ProjectBuilder *BuilderOf(uint uProject);	//NULL if it was not added.
	void CompileAll(void);
	void LinkAll(void);
	static void LinkOne(void *pContext, uint uIndex);

	const Solution *pSolution;
	List<uint> Wanted;
	List<uint> Order;					//The project of each of these:
	List<ProjectBuilder *> Builders;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
