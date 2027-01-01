////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VDBUILD_PROJECTBUILDER_CPP_
#define _VDBUILD_PROJECTBUILDER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ProjectBuilder, see ProjectBuilder.h. The messages of the compiler are as they are, except that paths in them are complete: the IDE finds the places
        of the errors in them, and does not have to know which project a line is of.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "Common/BuildTools/Files.h"
#include "ProjectBuilder.h"
#include "Common/FormFiles/ResourceFile.h"
#include "Common/FormFiles/FormFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define SDK_OPTIONS			DEVELOPMENT_DIRECTORY "\\SDK.rsp"
#define LIBRARIES_DIRECTORY	"System\\Libraries"
#define START_OBJECTS		DEVELOPMENT_DIRECTORY "\\Libraries"

//For the source of TightOS, besides those of the project: what Source\Common\Toolchain.bat has. Without optimization, the functions that ask for it need
//	-finline.
#define SYSTEM_OPTIONS		" -finline -Wno-write-strings -Wformat"
//Without a C library. gcc adds nothing for TightOS then, so what it usually adds is here. Libraries have -fPIC in place of -fpie.
#define FREE_OPTIONS		" -fno-exceptions -ffreestanding -fno-builtin -fno-plt -mno-direct-extern-access -fno-asynchronous-unwind-tables"

static Mutex OutputMutex;	//The messages of two do not mix. Also for the counts.
static Mutex CopyMutex;		//Two projects can need the same library in the same place.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//The full path of what comes with TightOS, on the disk that this application is on.
static String SystemFile(const char *sName)
{
	char sPath[APPLICATION_MAX_PATH];
	if(!FindSystemFile(sName, sPath))
	{
		FailBuild("%s was not found. It comes with TightOS.", sName);
	}
	return String(sPath);
}

static bool Contains(const String &Text, const char *sFind)
{
	const uint uFind = strlen(sFind);
	for(uint uAt = 0; uAt + uFind <= Text.Length(); uAt++)
	{
		if(strncmp(Text.Text() + uAt, sFind, uFind) == 0)
		{
			return true;
		}
	}
	return false;
}

//An argument as Job::Arguments has them: a quote in it has a \ before it.
static String Quoted(const String &Text)
{
	String Out(" \"");
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		Out += (*sText == '"') ? "\\" : "";
		Out += *sText;
	}
	return Out + "\"";
}

//gcc links these itself: a project only names them for ApplicationBuilder.
static bool IsStandardLibrary(const String &Name)
{
	return Name.IsSameName("Newlib") || Name.IsSameName("LibStdCxx");
}

static bool UsesStandardLibrary(const Project *pProject)
{
	for(uint uLibrary = 0; uLibrary < pProject->Libraries.Count(); uLibrary++)
	{
		if(IsStandardLibrary(pProject->Libraries[uLibrary]))
		{
			return true;
		}
	}
	return false;
}

//The source of TightOS, which a project with "system" includes headers from.
static bool HasSystemHeaders(const Project *pProject)
{
	const List<String> Headers = pProject->AllHeaders();
	for(uint uDirectory = 0; uDirectory < Headers.Count(); uDirectory++)
	{
		if(Files::Exists(pProject->FullPath(Headers[uDirectory]) + "\\Common\\Application\\API.h"))
		{
			return true;
		}
	}
	return false;
}

ProjectBuilder::ProjectBuilder(const Project *pProject, uint uNumber)
{
	this->pProject = pProject;
	this->uNumber = uNumber;
	this->Directory = pProject->Directory();
	this->ObjectsDirectory = pProject->ObjectsPath();
	this->Output = pProject->OutputPath();
	this->LinkStatePath = this->ObjectsDirectory + "\\" + Files::Name(this->Output) + ".link";
	this->bCpp = false;
	this->bStarted = false;
	this->bWorked = false;
	this->uErrors = 0;
	this->uWarnings = 0;
	this->eResult = BUILDRESULT_WAITING;
}

ProjectBuilder::~ProjectBuilder(void)
{
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		delete this->Jobs[uJob];
	}
}

void ProjectBuilder::Use(const Project *pOther, const ProjectBuilder *pBuilder)
{
	this->Used.Add(pOther);
	this->UsedBuilders.Add(pBuilder);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//What it prints.

void ProjectBuilder::Start(void)
{
	if(!this->bStarted)
	{
		this->bStarted = true;
		this->Print(String("------ Build started: Project: ") + this->pProject->Name + ", Configuration: " + this->pProject->Configuration().Name + " ------");
	}
}

//The place of the ":" after a path that a line starts with, when a number or a space follows. -1 if there is none.
static int EndOfPath(const char *sText)
{
	int iEnd = (sText[0] && sText[1] == ':') ? 2 : 0; //Not the one of a disk.
	while(sText[iEnd] && sText[iEnd] != ':')
	{
		iEnd++;
	}
	return (sText[iEnd] && iEnd > 0) ? iEnd : -1;
}

//"Source\Main.cpp:3:5: error: ..." and "In file included from Main.cpp:3," and what the linker says: "C:\Apps\Ld.bxe: Main.cpp:12: undefined ..."
String ProjectBuilder::WithFullPath(const String &Line) const
{
	static const char * const gBefore[] = { "In file included from ", "from " };
	uint uStart = 0;
	while(Line.Text()[uStart] == ' ')
	{
		uStart++;
	}
	for(uint uBefore = 0; uBefore < 2; uBefore++)
	{
		uStart += (strncmp(Line.Text() + uStart, gBefore[uBefore], strlen(gBefore[uBefore])) == 0) ? strlen(gBefore[uBefore]) : 0;
	}
	for(int iPart = 0; iPart < 2; iPart++)
	{
		const char *sText = Line.Text() + uStart;
		const int iEnd = EndOfPath(sText);
		if(iEnd < 0)
		{
			break;
		}
		if(sText[iEnd + 1] >= '0' && sText[iEnd + 1] <= '9')
		{
			const String Full = this->pProject->FullPath(String(sText, iEnd));
			return Full.IsEmpty() ? Line : Line.Start(uStart) + Full + (sText + iEnd);
		}
		uStart += iEnd + 1;
		while(Line.Text()[uStart] == ' ')
		{
			uStart++;
		}
	}
	return Line;
}

void ProjectBuilder::Print(const String &Text)
{
	static const char * const gErrors[] = { ": error: ", ": fatal error: ", ": error in ", ": undefined reference to ", ": multiple definition of ", ": cannot find " };
	char sNumber[16] = "";
	if(this->uNumber)
	{
		snprintf(sNumber, sizeof(sNumber), "%u>", this->uNumber);
	}
	String Out;
	uint uErrors = 0;
	uint uWarnings = 0;
	const char *sLine = Text.Text();
	while(*sLine)
	{
		const int iLength = IndexOf(sLine, '\n');
		const String Line = (iLength >= 0) ? String(sLine, iLength) : String(sLine);
		sLine += Line.Length() + ((iLength >= 0) ? 1 : 0);
		bool bError = strncmp(Line.Text(), "error: ", 7) == 0;
		for(uint uError = 0; uError < sizeof(gErrors) / sizeof(gErrors[0]) && !bError; uError++)
		{
			bError = Contains(Line, gErrors[uError]);
		}
		uErrors += bError ? 1 : 0;
		uWarnings += (!bError && Contains(Line, ": warning: ")) ? 1 : 0;
		Out += String(sNumber) + this->WithFullPath(Line) + "\n";
	}
	OutputMutex.Lock();
	printf("%s", Out.Text());
	this->uErrors += uErrors;
	this->uWarnings += uWarnings;
	OutputMutex.Unlock();
}

//eResult: SUCCEEDED becomes CURRENT when nothing was done, and a mistake in a form makes it FAILED.
void ProjectBuilder::Finish(BUILDRESULT eResult)
{
	this->eResult = (eResult != BUILDRESULT_SUCCEEDED) ? eResult : this->uErrors ? BUILDRESULT_FAILED : this->bWorked ? eResult : BUILDRESULT_CURRENT;
	if(this->eResult == BUILDRESULT_CURRENT && this->uNumber)
	{
		return; //In a solution, only what happens is of interest.
	}
	char sCounts[64];
	snprintf(sCounts, sizeof(sCounts), " - %u error(s), %u warning(s)", this->uErrors, this->uWarnings);
	const uint uErrorsBefore = this->uErrors;
	this->Print((this->eResult == BUILDRESULT_FAILED) ? this->pProject->Name + sCounts : this->pProject->Name + " -> " + this->Output
		+ (this->uWarnings ? sCounts : ""));
	this->uErrors = uErrorsBefore;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The commands.

//"Source\Hello.cpp" is "Obj\Debug\Source\Hello.cpp.o", so Hello.c next to it is another one. A file that is not below the project has "__" for "..".
String ProjectBuilder::ObjectPath(const String &Source) const
{
	String Name;
	for(const char *sText = Source.Text(); *sText; sText++)
	{
		if(sText[0] == '.' && sText[1] == '.' && (sText[2] == '\\' || sText[2] == '\0'))
		{
			Name += "__";
			sText++;
		}
		else{
			Name += (*sText == ':') ? '_' : *sText;
		}
	}
	return this->ObjectsDirectory + "\\" + Name + ".o";
}

String ProjectBuilder::CompilerOptions(FILEKIND eKind) const
{
	const Project *pFrom = this->pProject;
	const ProjectConfiguration &How = pFrom->Configuration();
	String Options;
	if(eKind == FILEKIND_NASM)
	{
		Options = How.bDebug ? " -f elf64 -g -F dwarf" : " -f elf64";
	}
	else{
		static const char * const gOptimizeOptions[OPTIMIZE_COUNT] = { " -O0", " -O2 -fno-omit-frame-pointer", " -Os -fno-omit-frame-pointer" };	//See SYS_THREAD_TRACE.
		Options = gOptimizeOptions[How.eOptimize];
		Options += pFrom->bWarnings ? " -Wall" : "";
		Options += How.bDebug ? " -g" : "";
		Options += pFrom->IsLibrary() ? " -fPIC" : "";
		Options += " -fdiagnostics-column-unit=byte";	//A tab is one character for the editor, not 8.
	}
	if(eKind == FILEKIND_CPP)
	{
		//The libraries of TightOS have no information about types, so a class made from Form would not link with it.
		Options += pFrom->Standard.IsEmpty() ? String() : String(" -std=") + pFrom->Standard;
		Options += " -fno-rtti";
		//Otherwise the debugger does not know what is in a class of a library, like Form.
		Options += How.bDebug ? " -femit-class-debug-always" : "";
	}
	if(pFrom->bSystem && eKind == FILEKIND_CPP)
	{
		const bool bFree = !UsesStandardLibrary(pFrom);
		Options += SYSTEM_OPTIONS;
		Options += bFree ? FREE_OPTIONS : "";
		Options += (bFree && !pFrom->IsLibrary()) ? " -fpie" : "";
	}
	const List<String> Defines = pFrom->AllDefines();
	for(uint uDefine = 0; uDefine < Defines.Count(); uDefine++)
	{
		Options += Quoted(String("-D") + Defines[uDefine]);
	}
	const List<String> Headers = pFrom->AllHeaders();
	for(uint uHeaders = 0; uHeaders < Headers.Count(); uHeaders++)
	{
		Options += Quoted(String("-I") + Headers[uHeaders]);
	}
	const String More = pFrom->AllCompilerOptions();
	if(eKind != FILEKIND_NASM && !More.IsEmpty())
	{
		Options += String(" ") + More;
	}
	return Options;
}

void ProjectBuilder::AddJob(const String &Source, FILEKIND eKind)
{
	if(this->Compilers[eKind].IsEmpty())
	{
		this->Compilers[eKind] = SystemFile((eKind == FILEKIND_CPP) ? VISUALDEV_DIRECTORY "\\G++" APPLICATION_EXTENSION
			: (eKind == FILEKIND_NASM) ? VISUALDEV_DIRECTORY "\\Nasm" APPLICATION_EXTENSION : VISUALDEV_DIRECTORY "\\Gcc" APPLICATION_EXTENSION);
	}
	this->bCpp = this->bCpp || eKind == FILEKIND_CPP;

	Job *pJob = new Job();
	pJob->Name = Source;
	pJob->Executable = this->Compilers[eKind];
	pJob->Directory = this->Directory;
	pJob->Output = this->ObjectPath(Source);
	const String List = Quoted(ObjectState::ListPath(pJob->Output));
	pJob->Arguments = (eKind == FILEKIND_NASM) ? this->CompilerOptions(eKind) + " -MD" + List : String(" -c") + this->CompilerOptions(eKind) + " -MMD -MF" + List;
	//Only with the preprocessor there is a list of headers, and the defines work.
	pJob->Arguments += (eKind == FILEKIND_GAS) ? " -x assembler-with-cpp" : "";
	pJob->Arguments += String(" -o") + Quoted(pJob->Output) + Quoted(Source);
	this->Jobs.Add(pJob);
}

//Resources.yaml and MainForm.form: the source that is made from them is compiled like one of the project.
bool ProjectBuilder::AddMade(const String &Relative, bool bGenerate)
{
	const String Path = this->pProject->FullPath(Relative);
	const CODEOPTIONS Options = this->pProject->CodeOptions();
	String Why;
	uint uLine = 0;
	bool bOK = true;
	if(ResourceFile::IsResourceFile(Relative))
	{
		ResourceFile Resources;
		Resources.Start(Path);
		bOK = !bGenerate || (Resources.Load(Path, &Why, &uLine) && Resources.Generate(Options, &Why, &uLine));
		this->bVersioned = this->bVersioned || Resources.HasVersion();
	}
	else{
		FormFile Form;
		Form.Start(Path);
		bOK = !bGenerate || (Form.Load(Path, &Why, &uLine) && Form.Generate(this->pProject->ResourcesPath(Relative), Options, &Why, &uLine));
	}
	if(!bOK)
	{
		char sPlace[32];
		snprintf(sPlace, sizeof(sPlace), ":%u: error: ", uLine ? uLine : 1);
		this->Start();
		this->Print(Relative + sPlace + Why);
		return false;
	}
	this->AddJob(Project::MadeFrom(Relative)[1], FILEKIND_CPP);
	return true;
}

//A project with "system" includes headers of the libraries of TightOS, which include what is made from their forms, like FileDialogDesign.h of Forms.
//	That is not in git, and only a build of the libraries makes it, which this is not.
bool ProjectBuilder::MakeLibraryCode(void)
{
	CODEOPTIONS Options;
	Options.bSystem = true;
	Options.bLibrary = true;
	bool bAll = true;
	const List<String> Headers = this->pProject->AllHeaders();
	for(uint uHeader = 0; uHeader < Headers.Count(); uHeader++)
	{
		const String Common = this->pProject->FullPath(Headers[uHeader]) + "\\Common";
		if(!Files::Exists(Common + "\\Application\\API.h"))
		{
			continue;
		}
		const List<String> Libraries = Files::InDirectory(Common, true);
		for(uint uLibrary = 0; uLibrary < Libraries.Count(); uLibrary++)
		{
			const List<String> Paths = Files::InDirectory(Libraries[uLibrary]);
			String Resources;
			for(uint uPath = 0; uPath < Paths.Count(); uPath++)
			{
				if(ResourceFile::IsResourceFile(Paths[uPath]))
				{
					Resources = Paths[uPath];
				}
			}
			String Why;
			uint uLine = 0;
			for(uint uPath = 0; uPath < Paths.Count(); uPath++)
			{
				bool bOK = true;
				if(ResourceFile::IsResourceFile(Paths[uPath]))
				{
					ResourceFile Made;
					bOK = Made.Load(Paths[uPath], &Why, &uLine) && Made.Generate(Options, &Why, &uLine);
				}
				else if(FormFile::IsFormFile(Paths[uPath]))
				{
					FormFile Made;
					bOK = Made.Load(Paths[uPath], &Why, &uLine) && Made.Generate(Resources, Options, &Why, &uLine);
				}
				if(!bOK)
				{
					char sPlace[32];
					snprintf(sPlace, sizeof(sPlace), ":%u: error: ", uLine ? uLine : 1);
					this->Start();
					this->Print(Paths[uPath] + sPlace + Why);
					bAll = false;
				}
			}
		}
	}
	return bAll;
}

bool ProjectBuilder::AddJobs(bool bGenerate)
{
	bool bAll = true;
	this->bVersioned = false;
	const List<String> &Sources = this->pProject->Files();
	for(uint uFile = 0; uFile < Sources.Count(); uFile++)
	{
		const String &Source = Sources[uFile];
		if(this->pProject->IsExcluded(Source))
		{
			continue;
		}
		if(ResourceFile::IsResourceFile(Source) || FormFile::IsFormFile(Source))
		{
			bAll = this->AddMade(Source, bGenerate) && bAll;
		}
		else if(this->pProject->IsCompiled(Source) && !this->pProject->IsMade(Source))
		{
			this->AddJob(Source, Project::KindOf(Source));
		}
	}
	//Only known when the Resources.yaml were read, and after a mistake in one it was already said what is wrong.
	if(bGenerate && bAll && !this->bVersioned)
	{
		this->Start();
		this->Print("error: the project has no version. Add it in Project, Resources.");
		bAll = false;
	}
	return bAll;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Compiling.

List<Job *> ProjectBuilder::Prepare(ObjectState *pState)
{
	if(!this->uNumber)
	{
		this->Start();
	}
	if(this->pProject->bSystem && !HasSystemHeaders(this->pProject))
	{
		this->Start();
		this->Print("error: the project is built like a part of TightOS (\"system\"), but there is no directory TightOS-System next to its repository. The variable TIGHTOS_SYSTEM can say where it is.");
		return List<Job *>();
	}
	if(this->pProject->bSystem && !this->MakeLibraryCode())
	{
		return List<Job *>();
	}
	const bool bAll = this->AddJobs(true);
	if(bAll && !this->Jobs.Count())
	{
		this->Start();
		this->Print("error: the project has no files that can be compiled");
	}
	List<Job *> Changed;
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		if(!pState->IsCurrent(this->Jobs[uJob]))
		{
			Changed.Add(this->Jobs[uJob]);
			Files::MakeDirectory(Files::Directory(this->Jobs[uJob]->Output));
			ObjectState::Remove(this->Jobs[uJob]);
		}
	}
	if(Changed.Count())
	{
		this->Start();
		Files::Delete(this->LinkStatePath);
	}
	return Changed;
}

//Several threads are in here.
void ProjectBuilder::Compile(Job *pJob)
{
	String Text;
	const bool bOK = pJob->Run(&Text);
	if(bOK)
	{
		ObjectState::Save(pJob, true);
	}
	Text = pJob->Name + "\n" + Text;
	if(!bOK && !Contains(Text, "error: "))
	{
		Text += String("\n") + pJob->Name + ":1: error: the compiler has failed";
	}
	this->bWorked = true;
	this->Print(Text);
}

bool ProjectBuilder::CompileFile(const String &Relative)
{
	if(this->pProject->bSystem)
	{
		(void)this->MakeLibraryCode();
	}
	(void)this->AddJobs(true);
	this->uErrors = 0; //Those in other files do not matter for this one.
	this->Start();
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		if(this->Jobs[uJob]->Name.IsSameName(Relative.Text()))
		{
			Files::MakeDirectory(Files::Directory(this->Jobs[uJob]->Output));
			ObjectState::Remove(this->Jobs[uJob]);
			this->Compile(this->Jobs[uJob]);
			char sCounts[64];
			snprintf(sCounts, sizeof(sCounts), " - %u error(s), %u warning(s)\n", this->uErrors, this->uWarnings);
			printf("%s%s", Files::Name(Relative).Text(), sCounts);
			return this->uErrors == 0;
		}
	}
	this->Print(String("error: ") + Relative + " is not a file of the project that is compiled");
	return false;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//Linking.

bool ProjectBuilder::IsReady(void)
{
	if(this->eResult != BUILDRESULT_WAITING)
	{
		return false;
	}
	if(this->uErrors)
	{
		this->Finish(BUILDRESULT_FAILED);
		return false;
	}
	for(uint uUsed = 0; uUsed < this->UsedBuilders.Count(); uUsed++)
	{
		const ProjectBuilder *pOther = this->UsedBuilders[uUsed];
		if(pOther && (pOther->eResult == BUILDRESULT_FAILED || pOther->eResult == BUILDRESULT_SKIPPED))
		{
			this->Start();
			this->Print(String("Skipped: ") + pOther->pProject->Name + ", which it uses, was not built.");
			this->eResult = BUILDRESULT_SKIPPED;
			return false;
		}
		if(pOther && pOther->eResult == BUILDRESULT_WAITING)
		{
			return false;
		}
	}
	return true;
}

static void AddStamp(String *pState, const String &Path)
{
	SYSFILEINFO Info;
	char sStamp[64];
	const bool bThere = Files::GetInfo(Path, &Info);
	snprintf(sStamp, sizeof(sStamp), " %llu %llu\r\n", bThere ? Files::TimeNumber(&Info.Modified) : 0ull, bThere ? Info.uSize : 0ull);
	*pState += Path + sStamp;
}

//An application only starts with the version of a library that it was linked with, so the libraries of TightOS are a part of it.
String ProjectBuilder::LinkState(const Job *pLink) const
{
	String State = pLink->CommandLine() + "\r\n";
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		AddStamp(&State, this->Jobs[uJob]->Output);
	}
	AddStamp(&State, SystemFile(SDK_OPTIONS));
	List<String> Libraries = Files::InDirectory(SystemFile(LIBRARIES_DIRECTORY));
	for(uint uUsed = 0; uUsed < this->Used.Count(); uUsed++)
	{
		AddStamp(&State, this->Used[uUsed]->OutputPath());
	}
	for(uint uDirectory = 0; uDirectory < this->pProject->LibraryDirectories.Count(); uDirectory++)
	{
		const String Path = this->pProject->FullPath(this->pProject->LibraryDirectories[uDirectory]);
		if(Files::DirectoryExists(Path))
		{
			Libraries.Add(Files::InDirectory(Path));
		}
	}
	for(uint uLibrary = 0; uLibrary < Libraries.Count(); uLibrary++)
	{
		const String Extension = Files::Extension(Libraries[uLibrary]);
		if((Extension.IsSameName(PROJECT_LIBRARY) || Extension.IsSameName(".a")) && !Libraries[uLibrary].IsSameName(this->Output.Text()))
		{
			AddStamp(&State, Libraries[uLibrary]);
		}
	}
	return State;
}

bool ProjectBuilder::ReplaceOutput(void)
{
	if(!Files::Exists(this->Output) || FileSystem::DeleteFile(this->Output.Text()))
	{
		return true;
	}
	this->Start();
	this->Print((FileSystem::LastError() == SFSERROR_IN_USE) ? String("error: ") + Files::Name(this->Output) + " is still running. Close it, and build again."
		: String("error: ") + this->Output + " can not be replaced: " + FileSystem::LastErrorText() + ".");
	return false;
}

//The libraries come after the objects: the linker only takes one that something before it uses.
bool ProjectBuilder::RunLinker(void)
{
	Job Link;
	Link.Name = Files::Name(this->Output);
	Link.Executable = SystemFile(this->bCpp ? VISUALDEV_DIRECTORY "\\G++" APPLICATION_EXTENSION : VISUALDEV_DIRECTORY "\\Gcc" APPLICATION_EXTENSION);
	Link.Directory = this->Directory;
	Link.Output = this->Output;
	Link.Arguments = this->pProject->IsLibrary() ? " -shared -fPIC" : "";
	Link.Arguments += String(" -o") + Quoted(this->Output);
	const bool bFree = this->pProject->bSystem && !UsesStandardLibrary(this->pProject);
	if(bFree && !this->pProject->IsLibrary())
	{
		//It has an ApplicationMain(). What gcc starts an application with has one that calls main().
		const String Objects = SystemFile(START_OBJECTS);
		Link.Arguments += Quoted(Objects + "\\Note.o") + Quoted(Objects + "\\start.obj");
	}
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		Link.Arguments += Quoted(this->Jobs[uJob]->Output);
	}
	for(uint uUsed = 0; uUsed < this->Used.Count(); uUsed++)
	{
		Link.Arguments += Quoted(String("-L") + Files::Directory(this->Used[uUsed]->OutputPath()));
	}
	for(uint uDirectory = 0; uDirectory < this->pProject->LibraryDirectories.Count(); uDirectory++)
	{
		Link.Arguments += Quoted(String("-L") + this->pProject->LibraryDirectories[uDirectory]);
	}
	for(uint uLibrary = 0; uLibrary < this->pProject->Libraries.Count(); uLibrary++)
	{
		if(!IsStandardLibrary(this->pProject->Libraries[uLibrary]))
		{
			Link.Arguments += Quoted(String("-l") + this->pProject->Libraries[uLibrary]);
		}
	}
	Link.Arguments += Quoted(String("@") + SystemFile(SDK_OPTIONS));
	//Not the libraries of C and C++: "new" is in that of TightOS too.
	Link.Arguments += bFree ? " -nostdlib -l:TIGHTOS.BXL -lgcc" : "";
	const String More = this->pProject->AllLinkerOptions();
	Link.Arguments += More.IsEmpty() ? String() : String(" ") + More;

	const String State = this->LinkState(&Link);
	if(Files::Exists(this->Output) && Files::Exists(this->LinkStatePath) && Files::ReadText(this->LinkStatePath).Is(State.Text()))
	{
		return true;
	}
	Files::Delete(this->LinkStatePath);
	if(!this->ReplaceOutput())
	{
		return false;
	}
	this->Start();
	this->bWorked = true;
	Files::MakeDirectory(Files::Directory(this->Output));
	String Text;
	const bool bOK = Link.Run(&Text);
	const uint uBefore = this->uErrors;
	this->Print(Text);
	if(bOK)
	{
		Files::WriteText(this->LinkStatePath, State);
	}
	else if(this->uErrors == uBefore)
	{
		this->Print("error: the linker has failed");
	}
	return bOK;
}

void ProjectBuilder::CopyLibraries(void)
{
	CopyMutex.Lock();
	for(uint uUsed = 0; uUsed < this->Used.Count(); uUsed++)
	{
		const String From = this->Used[uUsed]->OutputPath();
		const String To = Files::Directory(this->Output) + "\\" + Files::Name(From);
		if(!To.IsSameName(From.Text()) && Files::Exists(From))
		{
			Files::CopyIfChanged(From, To);
		}
	}
	CopyMutex.Unlock();
}

void ProjectBuilder::Link(void)
{
	const bool bOK = this->RunLinker();
	if(bOK)
	{
		this->CopyLibraries();
	}
	this->Finish(bOK ? BUILDRESULT_SUCCEEDED : BUILDRESULT_FAILED);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//Other files in these directories are not touched.
void ProjectBuilder::Clean(bool bOnly)
{
	(void)this->AddJobs(false);
	for(uint uJob = 0; uJob < this->Jobs.Count(); uJob++)
	{
		ObjectState::Remove(this->Jobs[uJob]);
		Files::Delete(ObjectState::ListPath(this->Jobs[uJob]->Output));
		delete this->Jobs[uJob];
	}
	this->Jobs.Clear();
	Files::Delete(this->LinkStatePath);
	if(bOnly)
	{
		this->eResult = this->ReplaceOutput() ? BUILDRESULT_SUCCEEDED : BUILDRESULT_FAILED;
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
