#pragma once

struct FTurnState;

namespace TurnRules
{
	bool IsLastTurnInRound(const FTurnState& State);
	void Advance(FTurnState& State);
}