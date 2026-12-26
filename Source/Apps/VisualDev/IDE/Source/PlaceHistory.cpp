////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PLACEHISTORY_CPP_
#define _VISUALDEV_PLACEHISTORY_CPP_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    PlaceHistory, see PlaceHistory.h.
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "PlaceHistory.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#define MAX_PLACES		100

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

//Without the last or the first one.
static void RemoveOne(List<HistoryPlace> *pList, bool bLast)
{
	List<HistoryPlace> Rest;
	for(uint uPlace = bLast ? 0 : 1; uPlace < pList->Count() - (bLast ? 1 : 0); uPlace++)
	{
		Rest.Add((*pList)[uPlace]);
	}
	*pList = Rest;
}

//Nothing if it is the same line as the last one.
void PlaceHistory::Push(List<HistoryPlace> *pTo, const HistoryPlace &Place)
{
	const uint uCount = pTo->Count();
	if(Place.Path.IsEmpty() || (uCount && (*pTo)[uCount - 1].iLine == Place.iLine && (*pTo)[uCount - 1].Path.IsSameName(Place.Path.Text())))
	{
		return;
	}
	if(uCount == MAX_PLACES)
	{
		RemoveOne(pTo, false);
	}
	pTo->Add(Place);
}

void PlaceHistory::Leave(const HistoryPlace &From)
{
	Push(&this->Before, From);
	this->After.Clear();
}

bool PlaceHistory::Move(List<HistoryPlace> *pFrom, List<HistoryPlace> *pTo, const HistoryPlace &From, HistoryPlace *pOut)
{
	if(!pFrom->Count())
	{
		return false;
	}
	*pOut = (*pFrom)[pFrom->Count() - 1];
	RemoveOne(pFrom, true);
	Push(pTo, From);
	return true;
}

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
