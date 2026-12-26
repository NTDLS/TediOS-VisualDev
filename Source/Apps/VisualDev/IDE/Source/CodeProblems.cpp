////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODEPROBLEMS_CPP_
#define _VISUALDEV_CODEPROBLEMS_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    The part of CodeCompletion for what is wrong in the code: clangd says it some time after it got a text, and the editor draws a squiggle under it.
    See CodeCompletion.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"

#include "CodeCompletion.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

void CodeCompletion::SetChecking(bool bOn)
{
	this->bChecking = bOn;
	for(uint uDocument = 0; uDocument < this->Documents.Count() && !bOn; uDocument++)
	{
		this->Documents[uDocument]->Editor.ClearSquiggles();
	}
	//What clangd found before does not come again, unless it starts again.
	if(bOn || (!this->bAutomatic && !this->bDescribing))
	{
		this->Restart();
	}
}

void CodeCompletion::Recheck(void)
{
	if(this->bChecking && this->pCurrent)
	{
		this->bRecheck = true;
		this->WaitForIdle();
	}
}

void CodeCompletion::OnProblemsFound(Component *pSender)
{
	this->SearchedFile(String(this->Server.ProblemPath()));
	for(uint uDocument = 0; uDocument < this->Documents.Count() && this->bChecking; uDocument++)
	{
		Document *pDocument = this->Documents[uDocument];
		//When more was typed since then, the places are wrong, and there will be another answer. The squiggles that are there move with the text.
		if(pDocument->ServerPath.IsSameName(this->Server.ProblemPath().Text()) && pDocument->Changes() == this->Server.ProblemVersion())
		{
			const List<CodeProblem> &Problems = this->Server.Problems();
			pDocument->Editor.ClearSquiggles();
			for(uint uProblem = Problems.Count(); uProblem > 0; uProblem--) //The first one stays where two are at the same place.
			{
				DisplayProblem(&pDocument->Editor, Problems[uProblem - 1]);
			}
		}
	}
}

//Where a line and a column are, inside of the text.
static long PositionOf(CodeEditor *pEditor, int iLine, int iColumn)
{
	const long iStart = (iLine < pEditor->LineCount()) ? pEditor->Send(SCI_POSITIONFROMLINE, iLine) : pEditor->Length();
	return (iStart + iColumn < pEditor->Length()) ? iStart + iColumn : pEditor->Length();
}

void CodeCompletion::DisplayProblem(CodeEditor *pEditor, const CodeProblem &Problem)
{
	long iStart = PositionOf(pEditor, Problem.iLine, Problem.iColumn);
	long iEnd = PositionOf(pEditor, Problem.iEndLine, Problem.iEndColumn);
	const long iLineStart = pEditor->Send(SCI_POSITIONFROMLINE, Problem.iLine);
	const long iLineEnd = pEditor->Send(SCI_GETLINEENDPOSITION, Problem.iLine);
	if(iEnd <= iStart)
	{
		iEnd = iStart + 1;
	}
	//Something is missing at the end of the line: under the last character, because there is nothing after it.
	if(iStart >= iLineEnd && iLineEnd > iLineStart)
	{
		iStart = iLineEnd - 1;
	}
	pEditor->AddSquiggle(Problem.bError ? SQUIGGLE_ERROR : SQUIGGLE_WARNING, iStart, iEnd - iStart, Problem.Text.Text(), Problem.Note.IsEmpty() ? NULL : Problem.Note.Text());
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
