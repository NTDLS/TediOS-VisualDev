////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_OPTIONS_CPP_
#define _VISUALDEV_OPTIONS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    Options, see Options.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "Options.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define USUAL_FONT_SIZE		12		//When the font of TightOS is the one of the BIOS, which has only one size.
#define MIN_TAB_SIZE		1
#define MAX_TAB_SIZE		16
#define YAML_INDENT			2
#define MAX_RULER			1000

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

Options::Options(void)
{
	this->iFontSize = 0;
	this->bBold = false;
	this->bOutputFont = true;
	this->iTabSize = 4;
	this->bSpaces = false;
	this->bLineNumbers = true;
	this->bFolding = true;
	this->bCursorLine = true;
	this->bWrap = false;
	this->bWhiteSpace = false;
	this->bGuides = false;
	this->iRuler = 0;
	this->bAutomatic = true;
	this->bChecking = true;
	this->bDescribing = true;
	this->bTrim = false;
	this->bOpenLast = true;
	this->bShowOutput = true;
	this->bShowErrors = true;
}

//What is not in the file stays as it is.
void Options::Load(const AppSettings &Saved)
{
	this->FontName = Saved.GetText("font_name", this->FontName.Text());
	this->iFontSize = Saved.Get("font_size", this->iFontSize);
	this->bBold = Saved.Get("font_bold", this->bBold) != 0;
	this->bOutputFont = Saved.Get("font_output", this->bOutputFont) != 0;
	this->iTabSize = Saved.Get("tab_size", this->iTabSize);
	this->bSpaces = Saved.Get("tab_spaces", this->bSpaces) != 0;
	this->bLineNumbers = Saved.Get("line_numbers", this->bLineNumbers) != 0;
	this->bFolding = Saved.Get("folding", this->bFolding) != 0;
	this->bCursorLine = Saved.Get("cursor_line", this->bCursorLine) != 0;
	this->bWrap = Saved.Get("wrap", this->bWrap) != 0;
	this->bWhiteSpace = Saved.Get("white_space", this->bWhiteSpace) != 0;
	this->bGuides = Saved.Get("guides", this->bGuides) != 0;
	this->iRuler = Saved.Get("ruler", this->iRuler);
	this->bAutomatic = Saved.Get("completion", this->bAutomatic) != 0;
	this->bChecking = Saved.Get("checking", this->bChecking) != 0;
	this->bDescribing = Saved.Get("describing", this->bDescribing) != 0;
	this->bTrim = Saved.Get("trim", this->bTrim) != 0;
	this->bOpenLast = Saved.Get("open_last", this->bOpenLast) != 0;
	this->bShowOutput = Saved.Get("show_output", this->bShowOutput) != 0;
	this->bShowErrors = Saved.Get("show_errors", this->bShowErrors) != 0;
	//Someone can have changed the file.
	this->iFontSize = (this->iFontSize < FONT_MIN_SIZE || this->iFontSize > FONT_MAX_SIZE) ? 0 : this->iFontSize;
	this->iTabSize = (this->iTabSize < MIN_TAB_SIZE || this->iTabSize > MAX_TAB_SIZE) ? 4 : this->iTabSize;
	this->iRuler = (this->iRuler < 0 || this->iRuler > MAX_RULER) ? 0 : this->iRuler;
}

void Options::Save(AppSettings *pSaved) const
{
	pSaved->SetText("font_name", this->FontName.Text());
	pSaved->Set("font_size", this->iFontSize);
	pSaved->Set("font_bold", this->bBold);
	pSaved->Set("font_output", this->bOutputFont);
	pSaved->Set("tab_size", this->iTabSize);
	pSaved->Set("tab_spaces", this->bSpaces);
	pSaved->Set("line_numbers", this->bLineNumbers);
	pSaved->Set("folding", this->bFolding);
	pSaved->Set("cursor_line", this->bCursorLine);
	pSaved->Set("wrap", this->bWrap);
	pSaved->Set("white_space", this->bWhiteSpace);
	pSaved->Set("guides", this->bGuides);
	pSaved->Set("ruler", this->iRuler);
	pSaved->Set("completion", this->bAutomatic);
	pSaved->Set("checking", this->bChecking);
	pSaved->Set("describing", this->bDescribing);
	pSaved->Set("trim", this->bTrim);
	pSaved->Set("open_last", this->bOpenLast);
	pSaved->Set("show_output", this->bShowOutput);
	pSaved->Set("show_errors", this->bShowErrors);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

const Font *Options::CodeFont(void) const
{
	if(this->FontName.IsEmpty() && !this->iFontSize && !this->bBold)
	{
		return NULL;
	}
	const Font *pSystem = Painter::FixedFont();
	const char *sName = !this->FontName.IsEmpty() ? this->FontName.Text() : pSystem ? pSystem->Name() : NULL;
	const int iSize = this->iFontSize ? this->iFontSize : pSystem ? pSystem->Size() : USUAL_FONT_SIZE;
	return sName ? Font::Get(sName, iSize, this->bBold) : NULL;
}

String Options::Indent(void) const
{
	String Out;
	for(int iSpace = 0; iSpace < this->iTabSize && this->bSpaces; iSpace++)
	{
		Out += ' ';
	}
	return this->bSpaces ? Out : String("\t");
}

void Options::Apply(ScintillaEditor *pEditor, const char *sLanguage) const
{
	const bool bYaml = sLanguage && strcmp(sLanguage, "yaml") == 0;
	const bool bMakefile = sLanguage && strcmp(sLanguage, "makefile") == 0;
	const bool bWithSpaces = bYaml || (this->bSpaces && !bMakefile);
	pEditor->SetFont(this->CodeFont());
	pEditor->SetLineNumbers(this->bLineNumbers);
	pEditor->SetFolding(this->bFolding);
	pEditor->SetCursorLine(this->bCursorLine);
	pEditor->Send(SCI_SETTABWIDTH, this->iTabSize);
	pEditor->Send(SCI_SETINDENT, bYaml ? YAML_INDENT : 0);	//0 is the size of a tab.
	pEditor->Send(SCI_SETUSETABS, !bWithSpaces);
	pEditor->Send(SCI_SETBACKSPACEUNINDENTS, bWithSpaces);
	pEditor->Send(SCI_SETWRAPMODE, this->bWrap ? SC_WRAP_WORD : SC_WRAP_NONE);
	pEditor->Send(SCI_SETWRAPINDENTMODE, SC_WRAPINDENT_INDENT);
	pEditor->Send(SCI_SETVIEWWS, this->bWhiteSpace ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
	pEditor->Send(SCI_SETINDENTATIONGUIDES, this->bGuides ? SC_IV_LOOKBOTH : SC_IV_NONE);
	pEditor->Send(SCI_SETEDGECOLUMN, this->iRuler);
	pEditor->Send(SCI_SETEDGEMODE, this->iRuler ? EDGE_LINE : EDGE_NONE);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
