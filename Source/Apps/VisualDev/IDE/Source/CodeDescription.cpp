////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEDESCRIPTION_CPP_
#define _VISUALDEV_CODEDESCRIPTION_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeDescription, see CodeDescription.h. This is what clangd writes, and all but the first line can be missing:

            ### instance-method `OnHello`

            ---
            -> `void`                                           What it returns. It is a real arrow.

            Parameters:

            - `Component * pSender`

            The comment, in one or more paragraphs.             Before it: "Type: `int`", "Value = `7`", "Size: 4 bytes".

            ---
            ```cpp
            // In MainForm
            private: void OnHello(Component *pSender)
            ```
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "CodeDescription.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define CODE_MARK		"```"
#define HEADER			"### "
#define RETURNS			"\xE2\x86\x92"
#define TYPE			"Type: "
#define SCOPE			"// In "
#define VALUE			"Value = `"
#define EXPANDS			"\n// Expands to\n"
#define MAX_LINES		12			//Of the text. The body of a macro can be long.

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

static bool Starts(const String &Line, const char *sWith)
{
	return strncmp(Line.Text(), sWith, strlen(sWith)) == 0;
}

//Takes the first line off.
static String TakeLine(const char **psText)
{
	const char *sText = *psText;
	uint uLength = 0;
	while(sText[uLength] && sText[uLength] != '\n')
	{
		uLength++;
	}
	*psText += uLength + (sText[uLength] ? 1 : 0);
	return String(sText, uLength);
}

//Without the backslashes and backticks of Markdown. In code, there are no backslashes, and a backtick is there twice.
static String Plain(const String &Line)
{
	String Out;
	bool bCode = false;
	for(const char *sText = Line.Text(); *sText; sText++)
	{
		if(*sText == '`')
		{
			if(bCode && sText[1] == '`')
			{
				Out += *sText++;
			}
			else{
				bCode = !bCode;
			}
			continue;
		}
		if(*sText == '\\' && !bCode && sText[1])
		{
			sText++;
		}
		Out += *sText;
	}
	uint uLength = Out.Length();
	while(uLength && Out.Text()[uLength - 1] == ' ')
	{
		uLength--;
	}
	return Out.Start(uLength);
}

static void AddLine(String *pOut, const String &Line)
{
	if(!Line.IsEmpty())
	{
		*pOut += pOut->IsEmpty() ? "" : "\n";
		*pOut += Line;
	}
}

bool CodeDescription::Read(const char *sMarkdown)
{
	this->Text = "";
	this->Note = "";
	String Header;
	String Type;
	String Value;
	String Scope;
	bool bParameters = false;		//The list follows, or goes on.
	while(*sMarkdown)
	{
		const String Line = TakeLine(&sMarkdown);
		if(Starts(Line, CODE_MARK))
		{
			//The definition. It has more backticks if there are three in it.
			uint uMark = 0;
			while(Line.Text()[uMark] == '`')
			{
				uMark++;
			}
			const String Mark = Line.Start(uMark);
			int iLines = 0;
			while(*sMarkdown)
			{
				const String Code = TakeLine(&sMarkdown);
				if(Starts(Code, Mark.Text()))
				{
					break;
				}
				if(!iLines && Scope.IsEmpty() && Starts(Code, SCOPE))
				{
					Scope = Code.From(3);
				}
				else if(!Code.IsEmpty() && iLines <= MAX_LINES)
				{
					AddLine(&this->Text, (iLines == MAX_LINES) ? String("...") : Code);
					iLines++;
				}
			}
			continue;
		}
		if(Line.IsEmpty() || Line.Is("---") || (bParameters && Starts(Line, "- ")))
		{
			continue;
		}
		bParameters = false;
		if(Starts(Line, HEADER))
		{
			Header = Plain(Line.From(strlen(HEADER)));
		}
		else if(Starts(Line, "Parameters:"))
		{
			bParameters = true;
		}
		else if(Starts(Line, TYPE))
		{
			Type = Plain(Line.From(strlen(TYPE)));
		}
		else if(Starts(Line, VALUE))
		{
			Value = Plain(Line);
		}
		//The definition has what it returns. The header with the declaration is not always the one to include.
		else if(!Starts(Line, RETURNS) && !Starts(Line, "provided by "))
		{
			AddLine(&this->Note, Plain(Line));
		}
	}
	if(this->Text.IsEmpty())
	{
		this->Text = Header;
	}
	//"#define SIZE 7" says that already.
	const int iExpands = InStr(EXPANDS, this->Text.Text());
	if(iExpands > 0)
	{
		const String Macro = this->Text.Start(iExpands);
		const String Body = String(" ") + this->Text.From(iExpands + strlen(EXPANDS));
		if(Body.Length() < Macro.Length() && Macro.From(Macro.Length() - Body.Length()).Is(Body.Text()))
		{
			this->Text = Macro;
		}
	}
	//For "auto", or a name for another type, it says more than the definition.
	String Before = Scope;
	if(!Type.IsEmpty() && InStr(Type.Text(), this->Text.Text()) < 0)
	{
		AddLine(&Before, String(TYPE) + Type);
	}
	//A variable that is not constant only starts with that value. The definition has it, and it can be another one by now.
	const bool bVariable = Starts(Header, "variable ") || Starts(Header, "static-property ");
	if(!bVariable || InStr("const", this->Text.Text()) >= 0)
	{
		AddLine(&Before, Value);
	}
	AddLine(&Before, this->Note);
	this->Note = Before;
	return !this->Text.IsEmpty();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
