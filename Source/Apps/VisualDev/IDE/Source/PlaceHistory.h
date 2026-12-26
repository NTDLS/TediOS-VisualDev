////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#ifndef _VISUALDEV_PLACEHISTORY_H_
#define _VISUALDEV_PLACEHISTORY_H_
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
/*
    PlaceHistory: the places that the user jumped from, like the pages of a browser.

            this->History.Leave(this->Here());          //Then it jumps.
            if(this->History.Back(this->Here(), &Place)) { ... }
*/
////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

#include "Common/BuildTools/Strings.h"

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////

class HistoryPlace {
public:
	HistoryPlace(void) : iLine(0), iColumn(0) { }

	String Path;		//Or the name of a file that was never saved. Empty for no place.
	int iLine;			//Both from 0.
	int iColumn;
};

class PlaceHistory {
public:
	void Leave(const HistoryPlace &From);	//Before a jump. There is nothing to go forward to after it.
	//Where to go from here. False if there is nothing.
	bool Back(const HistoryPlace &From, HistoryPlace *pOut) { return Move(&this->Before, &this->After, From, pOut); }
	bool Forward(const HistoryPlace &From, HistoryPlace *pOut) { return Move(&this->After, &this->Before, From, pOut); }
	bool CanGoBack(void) const { return this->Before.Count() != 0; }
	bool CanGoForward(void) const { return this->After.Count() != 0; }

private:
	static void Push(List<HistoryPlace> *pTo, const HistoryPlace &Place);
	static bool Move(List<HistoryPlace> *pFrom, List<HistoryPlace> *pTo, const HistoryPlace &From, HistoryPlace *pOut);

	List<HistoryPlace> Before;		//The last one is the next one to go to, in both.
	List<HistoryPlace> After;
};

////////////////////////////////////////////////////////////////////////////////////////////////////////////////////////
#endif
