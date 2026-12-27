////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_SOLUTIONBUILDER_CPP_
#define _VDBUILD_SOLUTIONBUILDER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    SolutionBuilder, see SolutionBuilder.h. What it prints is what Visual Studio prints: with several projects, a line starts with the number of its
        project.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "Common/BuildTools/ObjectState.h"
#include "SolutionBuilder.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MEMORY_FOR_JOB		((ui64)256 * 1024 * 1024)	//What g++ needs for a file with the C++ library, about.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

SolutionBuilder::SolutionBuilder(const Solution *pSolution)
{
	this->pSolution = pSolution;
}

SolutionBuilder::~SolutionBuilder(void)
{
	for(uint uBuilder = 0; uBuilder < this->Builders.Count(); uBuilder++)
	{
		delete this->Builders[uBuilder];
	}
}

static bool Has(const List<uint> &List, uint uFind)
{
	for(uint uItem = 0; uItem < List.Count(); uItem++)
	{
		if(List[uItem] == uFind)
		{
			return true;
		}
	}
	return false;
}

void SolutionBuilder::Add(uint uProject)
{
	if(this->pSolution->IsAvailable(uProject))
	{
		this->Wanted.Add(this->pSolution->Dependencies(uProject));
	}
	this->Wanted.Add(uProject);
}

void SolutionBuilder::AddAll(void)
{
	for(uint uProject = 0; uProject < this->pSolution->Count(); uProject++)
	{
		this->Wanted.Add(uProject);
	}
}

void SolutionBuilder::MakeBuilders(void)
{
	const List<uint> All = this->pSolution->BuildOrder();
	for(uint uProject = 0; uProject < All.Count(); uProject++)
	{
		if(Has(this->Wanted, All[uProject]))
		{
			this->Order.Add(All[uProject]);
		}
	}
	for(uint uProject = 0; uProject < this->Order.Count(); uProject++)
	{
		this->Builders.Add(new ProjectBuilder(this->pSolution->At(this->Order[uProject]), (this->Order.Count() > 1) ? uProject + 1 : 0));
	}
	for(uint uProject = 0; uProject < this->Order.Count(); uProject++)
	{
		const List<uint> Needed = this->pSolution->Dependencies(this->Order[uProject]);
		for(uint uOther = 0; uOther < Needed.Count(); uOther++)
		{
			this->Builders[uProject]->Use(this->pSolution->At(Needed[uOther]), this->BuilderOf(Needed[uOther]));
		}
	}
}

ProjectBuilder *SolutionBuilder::BuilderOf(uint uProject)
{
	for(uint uBuilder = 0; uBuilder < this->Order.Count(); uBuilder++)
	{
		if(this->Order[uBuilder] == uProject)
		{
			return this->Builders[uBuilder];
		}
	}
	return NULL;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//How many compilers can run at the same time without using all of the memory.
static uint MostJobs(void)
{
	SYSMEMORYINFO Info;
	GetMemoryInfo(&Info);
	const ui64 uJobs = Info.Status.uBytesFree / MEMORY_FOR_JOB;
	return uJobs ? (uint)uJobs : 1;
}

typedef struct _tag_Compile_Job {
	ProjectBuilder *pBuilder;
	Job *pJob;
} COMPILEJOB;

//Of RunParallel().
static void CompileOne(void *pContext, uint uIndex)
{
	const COMPILEJOB &Work = (*(const List<COMPILEJOB> *)pContext)[uIndex];
	Work.pBuilder->Compile(Work.pJob);
}

//All of them, also after an error: so all errors are known at once.
void SolutionBuilder::CompileAll(void)
{
	List<COMPILEJOB> Work;
	ObjectState State;
	for(uint uBuilder = 0; uBuilder < this->Builders.Count(); uBuilder++)
	{
		const List<Job *> Changed = this->Builders[uBuilder]->Prepare(&State);
		for(uint uJob = 0; uJob < Changed.Count(); uJob++)
		{
			COMPILEJOB New = { this->Builders[uBuilder], Changed[uJob] };
			Work.Add(New);
		}
	}
	RunParallel(Work.Count(), CompileOne, &Work, MostJobs());
}

//Of RunParallel().
void SolutionBuilder::LinkOne(void *pContext, uint uIndex)
{
	(*(List<ProjectBuilder *> *)pContext)[uIndex]->Link();
}

//Those whose libraries are ready at the same time, until there are none left.
void SolutionBuilder::LinkAll(void)
{
	for(;;)
	{
		List<ProjectBuilder *> Ready;
		for(uint uBuilder = 0; uBuilder < this->Builders.Count(); uBuilder++)
		{
			if(this->Builders[uBuilder]->IsReady())
			{
				Ready.Add(this->Builders[uBuilder]);
			}
		}
		if(!Ready.Count())
		{
			return;
		}
		RunParallel(Ready.Count(), LinkOne, &Ready, MostJobs());
	}
}

bool SolutionBuilder::Run(BUILDACTION eAction)
{
	static const char * const gTitles[] = { "Build", "Rebuild All", "Clean", "Compile" };
	const uint uStart = GetTickCount();
	this->MakeBuilders();
	uint uCounts[BUILDRESULT_COUNT] = { 0 };
	for(uint uProject = 0; uProject < this->pSolution->Count(); uProject++)
	{
		if(Has(this->Wanted, uProject) && !this->pSolution->IsAvailable(uProject))
		{
			printf("error: %s\n", this->pSolution->Reason(uProject).Text());
			uCounts[BUILDRESULT_FAILED]++;
		}
	}
	if(eAction == BUILD_ALL || eAction == BUILD_CLEAN)
	{
		for(uint uBuilder = 0; uBuilder < this->Builders.Count(); uBuilder++)
		{
			this->Builders[uBuilder]->Clean(eAction == BUILD_CLEAN);
		}
	}
	if(eAction != BUILD_CLEAN)
	{
		this->CompileAll();
		this->LinkAll();
	}
	for(uint uBuilder = 0; uBuilder < this->Builders.Count(); uBuilder++)
	{
		uCounts[this->Builders[uBuilder]->Result()]++;
	}
	const uint uTenths = (GetTickCount() - uStart) / 100;
	printf("========== %s: %u succeeded, %u failed, %u up-to-date, %u skipped, %u.%u seconds ==========\n", gTitles[eAction],
		uCounts[BUILDRESULT_SUCCEEDED], uCounts[BUILDRESULT_FAILED], uCounts[BUILDRESULT_CURRENT], uCounts[BUILDRESULT_SKIPPED], uTenths / 10, uTenths % 10);
	return !uCounts[BUILDRESULT_FAILED] && !uCounts[BUILDRESULT_SKIPPED];
}

bool SolutionBuilder::Compile(const String &Path)
{
	const Project *pProject = this->pSolution->ProjectOf(Path);
	if(!pProject)
	{
		printf("error: %s is in no project\n", Path.Text());
		return false;
	}
	ProjectBuilder Builder(pProject, 0);
	return Builder.CompileFile(pProject->RelativePath(Path));
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
