////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_ENTRY_CPP_
#define _VDBUILD_ENTRY_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    vdbuild: builds a project or a solution of Visual Dev. The IDE uses it, and batch files can.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "SolutionBuilder.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static const char HelpText[] =
	"vdbuild: builds a project or a solution of Visual Dev.\n"
	"\n"
	"Usage: vdbuild [file" PROJECT_EXTENSION " | file" SOLUTION_EXTENSION "] [options]\n"
	"\n"
	"Without a file, it is the only solution in the current directory, or else the only project. Only what has changed is compiled.\n"
	"\n"
	"  /configuration <name>   Like Release. The first one of the projects without it, which usually is Debug. Also /c.\n"
	"  /project <name>         Only this project of the solution, and those whose libraries it uses. Its complete path works too. More than one is possible. Also /p.\n"
	"  /rebuild                Compiles everything again.\n"
	"  /clean                  Deletes what was built.\n"
	"  /compile <file>         Compiles only this file, and does not link.\n"
	"  /list                   Displays the projects and their configurations, and builds nothing.\n"
	"\n"
	"Instead of what the projects say, for this build:\n"
	"  /optimize <how>         none, speed or size.\n"
	"  /debug <on | off>       Information for the debugger.\n"
	"  /warnings <on | off>    All that are usually useful.\n"
	"  /define <NAME[=value]>  Besides the others. More than one is possible.\n"
	"  /option <option>        For the compiler, like -march=native. More than one is possible.\n"
	"  /output <directory>     Where the applications and libraries go.\n"
	"\n"
	"Exit codes: 0 done, 1 there were errors.\n";

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static void OnFailure(const char *sReason)
{
	printf("error: %s\n========== Build: stopped ==========\n", sReason);
}

//What the options change in every project.
class Changes {
public:
	Changes(void) : iOptimize(-1), iDebug(-1), iWarnings(-1) { }
	void Apply(Project *pProject) const;

	int iOptimize;		//-1: as the project says.
	int iDebug;
	int iWarnings;
	List<String> Defines;
	String Options;
	String Output;
};

void Changes::Apply(Project *pProject) const
{
	ProjectConfiguration *pHow = &pProject->Configurations[pProject->ConfigurationIndex()];
	pHow->eOptimize = (this->iOptimize >= 0) ? (OPTIMIZE)this->iOptimize : pHow->eOptimize;
	pHow->bDebug = (this->iDebug >= 0) ? this->iDebug != 0 : pHow->bDebug;
	pProject->bWarnings = (this->iWarnings >= 0) ? this->iWarnings != 0 : pProject->bWarnings;
	pHow->Defines.Add(this->Defines);
	pHow->CompilerOptions += this->Options;
	pHow->Output = this->Output.IsEmpty() ? pHow->Output : this->Output + "\\" + Files::Name(pHow->Output);
}

//The only file with this extension in the current directory. Empty if there is none.
static String FindOnly(const char *sExtension)
{
	const List<String> Paths = Files::InDirectory(Files::Full("."));
	String Found;
	for(uint uPath = 0; uPath < Paths.Count(); uPath++)
	{
		if(Files::Extension(Paths[uPath]).IsSameName(sExtension))
		{
			if(!Found.IsEmpty())
			{
				FailBuild("There is more than one %s here. Say which one to build.", sExtension);
			}
			Found = Paths[uPath];
		}
	}
	return Found;
}

static String FindFile(void)
{
	const String Solution = FindOnly(SOLUTION_EXTENSION);
	const String Path = Solution.IsEmpty() ? FindOnly(PROJECT_EXTENSION) : Solution;
	if(Path.IsEmpty())
	{
		FailBuild("There is no solution (" SOLUTION_EXTENSION ") and no project (" PROJECT_EXTENSION ") in this directory. vdbuild /? displays what is possible.");
	}
	return Path;
}

//Which one of the words, -1 if it is none.
static int IndexOfWord(const char *sWord, const char *sFirst, const char *sSecond, const char *sThird = "")
{
	return (strcmpi(sWord, sFirst) == 0) ? 0 : (strcmpi(sWord, sSecond) == 0) ? 1 : (sThird[0] && strcmpi(sWord, sThird) == 0) ? 2 : -1;
}

static void DisplayList(const Solution &Work)
{
	for(uint uProject = 0; uProject < Work.Count(); uProject++)
	{
		const Project *pProject = Work.At(uProject);
		printf("%s, %s\n", pProject->Name.Text(), pProject->Path.Text());
		if(!Work.IsAvailable(uProject))
		{
			printf("  %s\n", Work.Reason(uProject).Text());
			continue;
		}
		for(uint uConfiguration = 0; uConfiguration < pProject->Configurations.Count(); uConfiguration++)
		{
			const ProjectConfiguration &How = pProject->Configurations[uConfiguration];
			printf("  %s: %s\n", How.Name.Text(), pProject->FullPath(How.Output).Text());
		}
	}
}

extern "C" int ApplicationMain(void)
{
	SetFailureHandler(OnFailure);
	const char *sArguments = GetArguments();
	char sWord[APPLICATION_MAX_PATH];
	char sValue[APPLICATION_MAX_PATH];
	String Path;
	String Configuration;
	String OnlyFile;
	List<String> Names;
	Changes Change;
	BUILDACTION eAction = BUILD_CHANGED;
	bool bList = false;
	bool bValid = true;
	while(bValid && NextArgument(&sArguments, sWord, sizeof(sWord)))
	{
		if(strcmpi(sWord, "/rebuild") == 0)
		{
			eAction = BUILD_ALL;
		}
		else if(strcmpi(sWord, "/clean") == 0)
		{
			eAction = BUILD_CLEAN;
		}
		else if(strcmpi(sWord, "/list") == 0)
		{
			bList = true;
		}
		else if(sWord[0] != '/' && Path.IsEmpty())
		{
			Path = sWord;
		}
		else if(sWord[0] != '/' || !NextArgument(&sArguments, sValue, sizeof(sValue)))
		{
			bValid = false;
		}
		else if(strcmpi(sWord, "/configuration") == 0 || strcmpi(sWord, "/c") == 0)
		{
			Configuration = sValue;
		}
		else if(strcmpi(sWord, "/project") == 0 || strcmpi(sWord, "/p") == 0)
		{
			Names.Add(sValue);
		}
		else if(strcmpi(sWord, "/compile") == 0)
		{
			eAction = BUILD_ONE;
			OnlyFile = Files::Full(sValue);
		}
		else if(strcmpi(sWord, "/optimize") == 0)
		{
			Change.iOptimize = IndexOfWord(sValue, "none", "speed", "size");
			bValid = Change.iOptimize >= 0;
		}
		else if(strcmpi(sWord, "/debug") == 0)
		{
			Change.iDebug = IndexOfWord(sValue, "off", "on");
			bValid = Change.iDebug >= 0;
		}
		else if(strcmpi(sWord, "/warnings") == 0)
		{
			Change.iWarnings = IndexOfWord(sValue, "off", "on");
			bValid = Change.iWarnings >= 0;
		}
		else if(strcmpi(sWord, "/define") == 0)
		{
			Change.Defines.Add(sValue);
		}
		else if(strcmpi(sWord, "/option") == 0)
		{
			Change.Options += String(" ") + sValue;
		}
		else if(strcmpi(sWord, "/output") == 0)
		{
			Change.Output = Files::Full(sValue);
		}
		else{
			bValid = false;
		}
	}
	if(!bValid)
	{
		printf("%s", HelpText);
		return (strcmp(sWord, "/?") == 0) ? 0 : 1;
	}

	Solution Work;
	String Why;
	if(!Work.Load((Path.IsEmpty() ? FindFile() : Path).Text(), &Why))
	{
		FailBuild("%s", Why.Text());
	}
	if(bList)
	{
		DisplayList(Work);
		return 0;
	}
	if(!Configuration.IsEmpty() && !Work.SelectConfiguration(Configuration))
	{
		FailBuild("There is no configuration %s.", Configuration.Text());
	}
	SolutionBuilder Builder(&Work);
	for(uint uName = 0; uName < Names.Count(); uName++)
	{
		const int iFound = Work.Find(Names[uName]);
		const int iProject = (iFound >= 0) ? iFound : Work.IndexOfPath(Names[uName]);
		if(iProject < 0)
		{
			FailBuild("There is no project %s in %s.", Names[uName].Text(), Work.MainPath().Text());
		}
		Builder.Add(iProject);
	}
	for(uint uProject = 0; uProject < Work.Count(); uProject++)
	{
		Change.Apply(Work.At(uProject));
	}
	if(eAction == BUILD_ONE)
	{
		return Builder.Compile(OnlyFile) ? 0 : 1;
	}
	if(!Names.Count())
	{
		Builder.AddAll();
	}
	return Builder.Run(eAction) ? 0 : 1;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
