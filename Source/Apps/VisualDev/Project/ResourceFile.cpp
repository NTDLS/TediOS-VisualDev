////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_RESOURCEFILE_CPP_
#define _VISUALDEV_RESOURCEFILE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    ResourceFile, see ResourceFile.h. The functions of BuildTools/Files.h that end the application are not used here: the IDE goes on after a mistake.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"
#include "Common/Text/Text.h"

#include "Common/BuildTools/Files.h"
#include "ResourceFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_TEXT_FILE		(16 * 1024 * 1024)

static const char * const gKinds[RESOURCE_COUNT] = { "images", "files", "strings" };

//What C++ has already, and Resources.h.
static const char * const gKeywords[] = { "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case", "catch", "char",
	"char16_t", "char32_t", "char8_t", "class", "co_await", "co_return", "co_yield", "compl", "concept", "const", "const_cast", "consteval", "constexpr",
	"constinit", "continue", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float",
	"for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
	"private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert",
	"static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
	"using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq", "NULL", "Resource" };

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static bool IsLetter(char cChar)
{
	return (cChar >= 'a' && cChar <= 'z') || (cChar >= 'A' && cChar <= 'Z') || cChar == '_';
}

static bool IsDigit(char cChar)
{
	return cChar >= '0' && cChar <= '9';
}

static String Replaced(const String &Text, char cFrom, char cTo)
{
	String Out;
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		Out += (*sText == cFrom) ? cTo : *sText;
	}
	return Out;
}

//In quotes, as C++ and yaml both read it. What is not ASCII stays as it is. bCode: only for C++, where "??" can start a trigraph.
static String Quote(const String &Text, bool bCode = false)
{
	String Out("\"");
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		switch(*sText)
		{
			case '"':	Out += "\\\"";	break;
			case '\\':	Out += "\\\\";	break;
			case '\n':	Out += "\\n";	break;
			case '\r':	Out += "\\r";	break;
			case '\t':	Out += "\\t";	break;
			case '?':	Out += (bCode && Out.Last() == '?') ? "\\?" : "?";	break;
			default:	Out += *sText;	break;
		}
	}
	return Out + "\"";
}

static bool ReadTextFile(const String &Path, String *pOut)
{
	SYSFILEINFO Info;
	File Input;
	if(!FileSystem::GetFileInfo(Path.Text(), &Info) || Info.uSize > MAX_TEXT_FILE || !Input.Open(Path.Text(), FILE_READ))
	{
		return false;
	}
	char *pText = (char *)malloc((uint)Info.uSize + 1);
	const bool bOK = pText && Input.Read(pText, (uint)Info.uSize) == (uint)Info.uSize;
	if(bOK)
	{
		*pOut = String(pText, (uint)Info.uSize);
	}
	free(pText);
	return bOK;
}

//Not when it has this text already: then nothing that uses it is compiled again.
static bool WriteTextFile(const String &Path, const String &Text, String *pWhy)
{
	String Old;
	if(ReadTextFile(Path, &Old) && Old.Is(Text.Text()))
	{
		return true;
	}
	File Output;
	const bool bOK = Output.Open(Path.Text(), FILE_WRITE | FILE_CREATE | FILE_TRUNCATE) && Output.Write(Text.Text(), Text.Length()) == Text.Length();
	if(!bOK)
	{
		*pWhy = Path + " could not be written: " + FileSystem::LastErrorText() + ".";
	}
	return bOK;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool ResourceFile::IsResourceFile(const String &Path)
{
	return Files::Name(Path).IsSameName(RESOURCES_FILE);
}

bool ResourceFile::IsName(const char *sText)
{
	if(!IsLetter(sText[0]))
	{
		return false;
	}
	for(const char *sChar = sText; *sChar; sChar++)
	{
		if(!IsLetter(*sChar) && !IsDigit(*sChar))
		{
			return false;
		}
	}
	for(uint uKeyword = 0; uKeyword < sizeof(gKeywords) / sizeof(gKeywords[0]); uKeyword++)
	{
		if(strcmp(sText, gKeywords[uKeyword]) == 0)
		{
			return false;
		}
	}
	return true;
}

String ResourceFile::NameFor(const String &Path)
{
	String From = Files::WithoutExtension(Files::Name(Path));
	uint uEnd = From.Length();
	while(uEnd && IsDigit(From.Text()[uEnd - 1]))
	{
		uEnd--;
	}
	if(uEnd > 1 && uEnd < From.Length() && From.Text()[uEnd - 1] == '_')
	{
		From = From.Start(uEnd - 1); //The size of an icon.
	}
	String Name;
	bool bCapital = true;
	for(const char *sText = From.Text(); *sText; sText++)
	{
		if(IsLetter(*sText) || IsDigit(*sText))
		{
			Name += bCapital ? ToUpper(*sText) : *sText;
		}
		bCapital = !IsLetter(*sText) && !IsDigit(*sText);
	}
	return IsName(Name.Text()) ? Name : String("Resource") + Name;
}

bool ResourceFile::HasName(const char *sName) const
{
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		if(this->Items[uItem].Name.Is(sName))
		{
			return true;
		}
	}
	return false;
}

String ResourceFile::FullPath(const String &Relative) const
{
	return Files::Combine(Files::Directory(this->Path), Relative);
}

String ResourceFile::HeaderPath(void) const
{
	return Files::Directory(this->Path) + "\\" RESOURCES_NAME ".h";
}

String ResourceFile::SourcePath(void) const
{
	return Files::Directory(this->Path) + "\\" RESOURCES_NAME ".cpp";
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void ResourceFile::Start(const String &Path)
{
	this->Path = Path;
	this->Comments = "# What is compiled into the application. Resources.h has it by these names, see Documentation/Guide/Resources.md.\r\n";
	this->Icons.Clear();
	this->Items.Clear();
}

//The reader of yaml does not keep lines, but a name is the first word of its line. An icon is anywhere in it.
uint ResourceFile::LineOf(const char *sName) const
{
	String Text;
	const uint uName = strlen(sName);
	uint uLine = 1;
	bool bStart = true;
	(void)ReadTextFile(this->Path, &Text);
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		if(*sText == '\n')
		{
			uLine++;
			bStart = true;
			continue;
		}
		const char *sFound = sText + ((*sText == '"' || *sText == '\'') ? 1 : 0);
		if(bStart && strncmp(sFound, sName, uName) == 0 && !IsLetter(sFound[uName]) && !IsDigit(sFound[uName]))
		{
			return uLine;
		}
		bStart = bStart && (*sText == ' ' || *sText == '\t');
	}
	return 1;
}

bool ResourceFile::Load(const String &Path, String *pWhy, uint *pLine)
{
	this->Start(Path);
	this->Comments = String();
	*pLine = 0;
	String Text;
	if(!ReadTextFile(Path, &Text))
	{
		*pWhy = Path + " could not be read: " + FileSystem::LastErrorText() + ".";
		return false;
	}
	for(const char *sLine = Text.Text(); *sLine == '#'; )
	{
		const int iEnd = IndexOf(sLine, '\n');
		const uint uLength = (iEnd >= 0) ? (uint)iEnd + 1 : strlen(sLine);
		this->Comments += String(sLine, uLength);
		sLine += uLength;
	}
	DataDocument Document;
	if(!Document.Parse(Text.Text(), Text.Length(), DATA_FORMAT_YAML))
	{
		*pWhy = String(Document.ErrorText()) + ".";
		*pLine = Document.ErrorLine();
		return false;
	}
	for(const DataNode *pPart = Document.Root() ? Document.Root()->First() : NULL; pPart; pPart = pPart->Next())
	{
		if(strcmp(pPart->Name(), "icon") == 0)
		{
			if(pPart->Kind() == DATA_VALUE && pPart->Text())
			{
				this->Icons.Add(Replaced(pPart->Text(), '/', '\\'));
			}
			for(const DataNode *pIcon = pPart->First(); pIcon; pIcon = pIcon->Next())
			{
				this->Icons.Add(Replaced(pIcon->Text() ? pIcon->Text() : "", '/', '\\'));
			}
			continue;
		}
		uint uKind = 0;
		while(uKind < RESOURCE_COUNT && strcmp(pPart->Name(), gKinds[uKind]) != 0)
		{
			uKind++;
		}
		if(uKind == RESOURCE_COUNT || pPart->Kind() == DATA_LIST || (pPart->Kind() == DATA_VALUE && pPart->Text() && pPart->Text()[0]))
		{
			*pWhy = (uKind == RESOURCE_COUNT) ? String("There is no \"") + pPart->Name() + "\" here, only icon, images, files and strings."
				: String("\"") + pPart->Name() + "\" needs names below it, like \"Open: ...\".";
			*pLine = this->LineOf(pPart->Name());
			return false;
		}
		for(const DataNode *pItem = pPart->First(); pItem; pItem = pItem->Next())
		{
			ResourceItem Item;
			Item.eKind = (RESOURCEKIND)uKind;
			Item.Name = pItem->Name();
			if(pItem->Kind() != DATA_VALUE)
			{
				*pWhy = Item.Name + " needs one text.";
				*pLine = this->LineOf(pItem->Name());
				return false;
			}
			Item.Value = pItem->Text() ? pItem->Text() : "";
			if(uKind != RESOURCE_STRING)
			{
				Item.Value = Replaced(Item.Value, '/', '\\');
			}
			this->Items.Add(Item);
		}
	}
	return true;
}

bool ResourceFile::Save(String *pWhy) const
{
	String Text(this->Comments);
	if(this->Icons.Count())
	{
		Text += "icon: [";
		for(uint uIcon = 0; uIcon < this->Icons.Count(); uIcon++)
		{
			Text += uIcon ? ", " : "";
			Text += Quote(Replaced(this->Icons[uIcon], '\\', '/'));
		}
		Text += "]\r\n";
	}
	for(uint uKind = 0; uKind < RESOURCE_COUNT; uKind++)
	{
		bool bFirst = true;
		for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
		{
			const ResourceItem &Item = this->Items[uItem];
			if(Item.eKind != (RESOURCEKIND)uKind)
			{
				continue;
			}
			Text += bFirst ? String(gKinds[uKind]) + ":\r\n" : String();
			Text += String("  ") + Item.Name + ": " + Quote((uKind == RESOURCE_STRING) ? Item.Value : Replaced(Item.Value, '\\', '/')) + "\r\n";
			bFirst = false;
		}
	}
	return WriteTextFile(this->Path, Text, pWhy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool ResourceFile::Check(String *pWhy, uint *pLine) const
{
	SYSFILEINFO Info;
	*pLine = 0;
	for(uint uIcon = 0; uIcon < this->Icons.Count(); uIcon++)
	{
		const String Full = this->FullPath(this->Icons[uIcon]);
		const bool bPng = Files::Extension(Full).IsSameName(".png");
		if(!bPng || !FileSystem::GetFileInfo(Full.Text(), &Info) || (Info.uAttributes & FILEATTRIB_DIRECTORY))
		{
			*pWhy = bPng ? Full + " was not found." : String("The icon must be a .png file: ") + Full;
			*pLine = this->LineOf("icon");
			return false;
		}
	}
	StringSet Names;
	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		const ResourceItem &Item = this->Items[uItem];
		*pLine = this->LineOf(Item.Name.Text());
		if(!IsName(Item.Name.Text()))
		{
			*pWhy = String("\"") + Item.Name + "\" can not be a name in C++: use letters, digits and _, start with a letter, and no word of the language.";
			return false;
		}
		if(!Names.Add(Item.Name.Text()))
		{
			*pWhy = Item.Name + " is there twice. Images, files and strings share their names.";
			return false;
		}
		const String Full = this->FullPath(Item.Value);
		if(Item.eKind != RESOURCE_STRING && (Item.Value.IsEmpty() || !FileSystem::GetFileInfo(Full.Text(), &Info) || (Info.uAttributes & FILEATTRIB_DIRECTORY)))
		{
			*pWhy = Item.Name + (Item.Value.IsEmpty() ? String(" needs a file.") : String(": ") + Full + " was not found.");
			return false;
		}
	}
	*pLine = 0;
	return true;
}

//An array with the bytes of a file, and a 0 after them.
static String Embedded(const String &Name, const String &Path)
{
	return String("static const unsigned char ") + Name + "[] = {\r\n#embed \"" + Replaced(Path, '\\', '/') + "\" suffix(, 0) if_empty(0)\r\n};\r\n";
}

bool ResourceFile::Generate(String *pWhy, uint *pLine) const
{
	if(!this->Check(pWhy, pLine))
	{
		return false;
	}
	const String Line("////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////\r\n");
	const String Note("/*\r\n    Made from " RESOURCES_FILE " by Visual Dev: do not change it here. See Documentation/Guide/Resources.md.\r\n*/\r\n");
	String Header = Line + "#ifndef _RESOURCES_H_\r\n#define _RESOURCES_H_\r\n" + Line + Note + Line + "\r\n#include <TediOS/Imaging/Resource.h>\r\n\r\n" + Line
		+ "\r\nnamespace Resources {\r\n";
	String Source = Line + Note + Line + "\r\n#include \"" RESOURCES_NAME ".h\"\r\n\r\n"
		+ "#pragma GCC diagnostic ignored \"-Wpedantic\"\r\n#pragma GCC diagnostic ignored \"-Wc++26-extensions\"	//#embed is one, but gcc has it in all versions of C++.\r\n\r\n" + Line + "\r\n";

	for(uint uItem = 0; uItem < this->Items.Count(); uItem++)
	{
		const ResourceItem &Item = this->Items[uItem];
		if(Item.eKind == RESOURCE_STRING)
		{
			Header += String("\textern const char ") + Item.Name + "[];\r\n";
			Source += String("const char Resources::") + Item.Name + "[] = " + Quote(Item.Value, true) + ";\r\n\r\n";
			continue;
		}
		const String Data = String("gData") + Item.Name;
		Header += String("\textern Resource ") + Item.Name + ";\t//" + Replaced(Item.Value, '\\', '/') + "\r\n";
		Source += Embedded(Data, Item.Value) + "Resource Resources::" + Item.Name + " = { " + Data + ", sizeof(" + Data + ") - 1, 0, false };\r\n\r\n";
	}
	Header += String("}\r\n\r\n") + Line + "#endif\r\n";

	if(this->Icons.Count())
	{
		Source += Line + "//The icon of the application, see Imaging/ApplicationIcon.h. The end of the name of the section is for the assembler:"
			" it is not loaded into memory.\r\n\r\n"
			+ "#define ICON_SECTION\t__attribute__((section(\".tedios.icon,\\\"\\\",@progbits#\"), used, aligned(8)))\r\n\r\n";
	}
	for(uint uIcon = 0; uIcon < this->Icons.Count(); uIcon++)
	{
		char sIcon[24];
		snprintf(sIcon, sizeof(sIcon), "gIcon%u", uIcon);
		const String Path = Replaced(this->Icons[uIcon], '\\', '/');
		Source += String("static const struct {\r\n\tunsigned int uBytes;\r\n\tunsigned char Data[sizeof((const unsigned char []) {\r\n#embed \"") + Path
			+ "\"\r\n\t})];\r\n} " + sIcon + " ICON_SECTION = { sizeof(" + sIcon + ".Data), {\r\n#embed \"" + Path + "\"\r\n} };\r\n\r\n";
	}
	Source += Line;
	return WriteTextFile(this->HeaderPath(), Header, pWhy) && WriteTextFile(this->SourcePath(), Source, pWhy);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
