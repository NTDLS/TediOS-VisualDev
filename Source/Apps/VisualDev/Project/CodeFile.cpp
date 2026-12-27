////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEFILE_CPP_
#define _VISUALDEV_CODEFILE_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The functions of CodeFile.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/Application/API.h"

#include "CodeFile.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_TEXT_FILE		(16 * 1024 * 1024)

//What C++ has already, and the headers of what is made.
static const char * const gKeywords[] = { "alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break", "case", "catch", "char",
	"char16_t", "char32_t", "char8_t", "class", "co_await", "co_return", "co_yield", "compl", "concept", "const", "const_cast", "consteval", "constexpr",
	"constinit", "continue", "decltype", "default", "delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false", "float",
	"for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace", "new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
	"private", "protected", "public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert",
	"static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef", "typeid", "typename", "union", "unsigned",
	"using", "virtual", "void", "volatile", "wchar_t", "while", "xor", "xor_eq", "NULL", "Resource" };

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

bool CodeFile::IsLetter(char cChar)
{
	return (cChar >= 'a' && cChar <= 'z') || (cChar >= 'A' && cChar <= 'Z') || cChar == '_';
}

bool CodeFile::IsDigit(char cChar)
{
	return cChar >= '0' && cChar <= '9';
}

String CodeFile::Replaced(const String &Text, char cFrom, char cTo)
{
	String Out;
	for(const char *sText = Text.Text(); *sText; sText++)
	{
		Out += (*sText == cFrom) ? cTo : *sText;
	}
	return Out;
}

String CodeFile::Quote(const String &Text, bool bCode)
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

bool CodeFile::Read(const String &Path, String *pOut)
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

bool CodeFile::Write(const String &Path, const String &Text, String *pWhy)
{
	String Old;
	if(Read(Path, &Old) && Old.Is(Text.Text()))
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

bool CodeFile::IsName(const char *sText)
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

String CodeFile::CommentsOf(const String &Text)
{
	const char *sLine = Text.Text();
	while(*sLine == '#')
	{
		const int iEnd = IndexOf(sLine, '\n');
		sLine += (iEnd >= 0) ? (uint)iEnd + 1 : strlen(sLine);
	}
	return Text.Start(sLine - Text.Text());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
