#include "TurnRules.h"
#include "TurnState.h"

bool TurnRules::IsLastTurnInRound(const FTurnState& State)
{
	return !State.Order.IsEmpty() && State.CurrentIndex == State.Order.Num() - 1;
}

void TurnRules::Advance(FTurnState& State)
{
	check(State.Order.IsValidIndex(State.CurrentIndex));

	const bool bLastTurnInRound = IsLastTurnInRound(State);
	State.CurrentIndex = bLastTurnInRound ? 0 : State.CurrentIndex + 1;
	++State.TurnNumber;

	if (bLastTurnInRound)
	{
		++State.Round;
	}
}
