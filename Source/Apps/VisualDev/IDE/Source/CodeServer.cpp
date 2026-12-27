////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_CODESERVER_CPP_
#define _VISUALDEV_CODESERVER_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    CodeServer, see CodeServer.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/STDLib.H"
#include "Common/String.H"
#include "Common/sprintf.H"
#include "Common/Application/API.h"

#include "CodeServer.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define POLL_WAITING		10		//Milliseconds, while somebody waits for an answer.
#define POLL_IDLE			100

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

CodeServer::CodeServer(void)
{
	this->uAsked = 0;
	this->uParametersAsked = 0;
	this->uSymbolAsked = 0;
	this->uLocateAsked = 0;
	this->uDescribeAsked = 0;
	this->bOnlyDeclared = false;
	this->iParameter = 0;
	this->uAnswered = 0;
	this->uWrongVersion = 0;
	this->Poll.SetInterval(POLL_IDLE);
	this->Poll.Tick.Add(this, &CodeServer::OnPoll);
}

CodeServer::~CodeServer(void)
{
	this->CodeServer::Stop();
}

void CodeServer::Stop(void)
{
	this->Poll.Stop();
	this->CodeClient::Stop();
	this->uAsked = 0;
	this->uParametersAsked = 0;
	this->uSymbolAsked = 0;
	this->uLocateAsked = 0;
	this->uDescribeAsked = 0;
}

void CodeServer::OnStarted(void)
{
	this->Poll.SetInterval(POLL_WAITING);
	this->Poll.Start();
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

uint CodeServer::Complete(const String &Path, int iLine, int iColumn, char cTyped)
{
	this->Cancel();
	char sMore[80];
	snprintf(sMore, sizeof(sMore), ",\"context\":{\"triggerKind\":2,\"triggerCharacter\":\"%s%c\"}", (cTyped == '"') ? "\\" : "", cTyped);
	this->uAsked = this->AskNow("textDocument/completion", Path, iLine, iColumn, cTyped ? sMore : NULL);
	return this->uAsked;
}

uint CodeServer::AskParameters(const String &Path, int iLine, int iColumn)
{
	this->CancelParameters();
	this->uParametersAsked = this->AskNow("textDocument/signatureHelp", Path, iLine, iColumn);
	return this->uParametersAsked;
}

uint CodeServer::Locate(const String &Path, int iLine, int iColumn, bool bDeclaration)
{
	this->CancelLocate();
	this->Symbol = "";
	this->Container = "";
	this->bOnlyDeclared = false;
	this->uSymbolAsked = this->AskNow("textDocument/symbolInfo", Path, iLine, iColumn);
	this->uLocateAsked = this->AskNow(bDeclaration ? "textDocument/declaration" : "textDocument/definition", Path, iLine, iColumn);
	return this->uLocateAsked;
}

uint CodeServer::Describe(const String &Path, int iLine, int iColumn)
{
	this->CancelDescribe();
	this->uDescribeAsked = this->AskNow("textDocument/hover", Path, iLine, iColumn);
	return this->uDescribeAsked;
}

void CodeServer::CancelLocate(void)
{
	this->CancelQuestion(&this->uSymbolAsked);
	this->CancelQuestion(&this->uLocateAsked);
}

uint CodeServer::AskNow(const char *sMethod, const String &Path, int iLine, int iColumn, const char *sMore)
{
	const uint uQuestion = this->Ask(sMethod, Path, iLine, iColumn, sMore);
	this->Poll.SetInterval(POLL_WAITING);
	return uQuestion;
}

void CodeServer::Cancel(void)
{
	this->CancelQuestion(&this->uAsked);
}

void CodeServer::CancelParameters(void)
{
	this->CancelQuestion(&this->uParametersAsked);
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
//The answers.

void CodeServer::OnPoll(Component *pSender)
{
	if(this->Read(0) && !this->uAsked && !this->uParametersAsked && !this->uLocateAsked && !this->uDescribeAsked)
	{
		this->Poll.SetInterval(POLL_IDLE);
	}
}

void CodeServer::OnProblems(const String &Path, uint uVersion, const List<CodeProblem> &Problems)
{
	this->WrongPath = Path;
	this->uWrongVersion = uVersion;
	this->Wrong = Problems;
	this->ProblemsFound.Raise(NULL);
}

void CodeServer::OnAnswer(uint uQuestion, const DataDocument &Message)
{
	if(uQuestion == this->uAsked)
	{
		this->uAsked = 0;
		this->uAnswered = uQuestion;
		this->ReadItems(Message.Find("result.items")); //After an error there is none.
		this->Completed.Raise(NULL);
	}
	else if(uQuestion == this->uParametersAsked)
	{
		this->uParametersAsked = 0;
		this->uAnswered = uQuestion;
		this->iParameter = Message.GetInt("result.activeParameter", 0);
		this->ReadSignatures(Message.Find("result.signatures"));
		this->ParametersFound.Raise(NULL);
	}
	else if(uQuestion == this->uSymbolAsked)
	{
		this->uSymbolAsked = 0;
		const DataNode *pSymbols = Message.Find("result");
		this->ReadSymbol(pSymbols ? pSymbols->First() : NULL);
	}
	else if(uQuestion == this->uLocateAsked)
	{
		this->uLocateAsked = 0;
		this->uAnswered = uQuestion;
		this->Located.Clear();
		const DataNode *pPlaces = Message.Find("result");
		for(const DataNode *pPlace = pPlaces ? pPlaces->First() : NULL; pPlace; pPlace = pPlace->Next())
		{
			CodePlace New;
			if(ReadPlace(pPlace, &New))
			{
				this->Located.Add(New);
			}
		}
		this->PlacesFound.Raise(NULL);
	}
	else if(uQuestion == this->uDescribeAsked)
	{
		this->uDescribeAsked = 0;
		this->uAnswered = uQuestion;
		(void)this->About.Read(TextOf(Message.Find("result.contents.value")));
		this->About.Text = FromUTF8(this->About.Text.Text());
		this->About.Note = FromUTF8(this->About.Note.Text());
		this->About.iLine = Message.GetInt("result.range.start.line", 0);
		this->About.iColumn = Message.GetInt("result.range.start.character", 0);
		this->About.iEndLine = Message.GetInt("result.range.end.line", 0);
		this->About.iEndColumn = Message.GetInt("result.range.end.character", 0);
		this->Described.Raise(NULL);
	}
}

void CodeServer::ReadItems(const DataNode *pItems)
{
	this->Found.Clear();
	for(const DataNode *pItem = pItems ? pItems->First() : NULL; pItem; pItem = pItem->Next())
	{
		CodeItem New;
		const char *sLabel = TextOf(pItem->Child("label"));
		while(*sLabel == ' ')
		{
			sLabel++;
		}
		New.Name = FromUTF8(sLabel);
		New.NewText = FromUTF8(TextOf(pItem->Find("textEdit.newText")));
		New.iLine = atoi(TextOf(pItem->Find("textEdit.range.start.line")));
		New.iColumn = atoi(TextOf(pItem->Find("textEdit.range.start.character")));
		New.iKind = atoi(TextOf(pItem->Child("kind")));
		//"int" and "(const char *sText)", or "[3 overloads]" and "(...)", which says nothing more.
		New.Detail = FromUTF8(TextOf(pItem->Child("detail")));
		const String Parameters = (New.Detail.Text()[0] == '[') ? String() : FromUTF8(TextOf(pItem->Find("labelDetails.detail")));
		New.Detail += (New.Detail.IsEmpty() || Parameters.IsEmpty()) ? "" : " ";
		New.Detail += Parameters;
		if(!New.Name.IsEmpty() && !New.NewText.IsEmpty())
		{
			this->Found.Add(New);
		}
	}
}

void CodeServer::ReadSymbol(const DataNode *pSymbol)
{
	const DataNode *pDeclared = pSymbol ? pSymbol->Child("declarationRange") : NULL;
	if(!pDeclared)
	{
		return; //A macro has none.
	}
	this->Symbol = FromUTF8(TextOf(pSymbol->Child("name")));
	const String In = FromUTF8(TextOf(pSymbol->Child("containerName")));
	const bool bColons = In.Length() > 2 && In.From(In.Length() - 2).Is("::");
	this->Container = bColons ? In.Start(In.Length() - 2) : In;
	this->bOnlyDeclared = ReadPlace(pDeclared, &this->Declared) && !pSymbol->Child("definitionRange");
}

//clangd writes "SetText(const char *sText) -> void". This makes it "void SetText(const char *sText)", as it is in the code.
void CodeServer::ReadSignatures(const DataNode *pSignatures)
{
	this->Calls.Clear();
	for(const DataNode *pSignature = pSignatures ? pSignatures->First() : NULL; pSignature; pSignature = pSignature->Next())
	{
		CodeSignature New;
		const String Label = FromUTF8(TextOf(pSignature->Child("label")));
		New.Text = Label;
		int iLastEnd = 0;
		const DataNode *pParameters = pSignature->Child("parameters");
		for(const DataNode *pParameter = pParameters ? pParameters->First() : NULL; pParameter; pParameter = pParameter->Next())
		{
			const DataNode *pPlace = pParameter->Child("label");
			const DataNode *pStart = pPlace ? pPlace->First() : NULL;
			const int iStart = atoi(TextOf(pStart));
			const int iEnd = pStart ? atoi(TextOf(pStart->Next())) : 0;
			CodeSignature::Range Place;
			Place.iStart = (iStart < 0 || iEnd < iStart || iEnd > (int)Label.Length()) ? 0 : iStart;
			Place.iLength = (iStart < 0 || iEnd < iStart || iEnd > (int)Label.Length()) ? 0 : iEnd - iStart;
			New.Parameters.Add(Place);
			iLastEnd = Place.iStart + Place.iLength;
		}
		const uint uArrow = FindText(Label.Text(), Label.Length(), iLastEnd, " -> ");
		if(uArrow < Label.Length())
		{
			String Start = Label.From(uArrow + strlen(" -> "));
			Start += (Start.Last() == '*' || Start.Last() == '&') ? "" : " ";
			New.Text = Start + Label.Start(uArrow);
			New.iName = (int)Start.Length();
			for(uint uParameter = 0; uParameter < New.Parameters.Count(); uParameter++)
			{
				New.Parameters[uParameter].iStart += New.iName;
			}
		}
		const DataNode *pNote = pSignature->Child("documentation");
		New.Note = FromUTF8(TextOf((pNote && pNote->Child("value")) ? pNote->Child("value") : pNote));
		if(!Label.IsEmpty())
		{
			this->Calls.Add(New);
		}
	}
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
