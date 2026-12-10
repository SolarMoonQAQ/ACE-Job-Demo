#include "TurnComponent.h"

#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "Templates/UnrealTemplate.h"
#include "TimerManager.h"
#include "TurnRules.h"

bool UTurnComponent::Start(const TArray<AActor*>& Order)
{
	if (bIsTransitioning || IsRunning() || Order.IsEmpty()
		|| Order.ContainsByPredicate([](const AActor* Participant) { return !IsValid(Participant); }))
	{
		return false;
	}

	TGuardValue TransitionGuard(bIsTransitioning, true);
	State.Order = TArray<TObjectPtr<AActor>>(Order);
	State.CurrentIndex = 0;
	State.Round = 1;
	++State.TurnNumber;
	OnRoundStarted.Broadcast();
	if (!bIsFinishing)
	{
		OnTurnStarted.Broadcast();
	}
	OnTurnChanged.Broadcast();
	return true;
}

bool UTurnComponent::EndTurn(const int32 ExpectedTurnNumber)
{
	if (bIsTransitioning || bIsFinishing || bTurnEndBlocked || !IsRunning() || ExpectedTurnNumber != State.TurnNumber)
	{
		return false;
	}

	TGuardValue TransitionGuard(bIsTransitioning, true);
	const bool bLastTurnInRound = TurnRules::IsLastTurnInRound(State);
	OnTurnEnded.Broadcast();

	if (bLastTurnInRound)
	{
		OnRoundEnded.Broadcast();
	}

	if (bIsFinishing)
	{
		OnTurnChanged.Broadcast();
		return true;
	}

	TurnRules::Advance(State);

	if (bLastTurnInRound)
	{
		OnRoundStarted.Broadcast();
	}

	if (!bIsFinishing)
	{
		OnTurnStarted.Broadcast();
	}
	OnTurnChanged.Broadcast();
	return true;
}

void UTurnComponent::Stop()
{
	if (bIsTransitioning || !IsRunning())
	{
		return;
	}

	TGuardValue TransitionGuard(bIsTransitioning, true);
	OnTurnEnded.Broadcast();
	GetWorld()->GetTimerManager().ClearTimer(FinishTimer);
	State.CurrentIndex = INDEX_NONE;
	State.Order.Reset();
	bIsFinishing = false;
	bTurnEndBlocked = false;
	OnTurnChanged.Broadcast();
}

void UTurnComponent::FinishAfter(const float Delay)
{
	if (bIsFinishing || !IsRunning())
	{
		return;
	}

	bIsFinishing = true;
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	if (Delay > 0.f)
	{
		Timers.SetTimer(FinishTimer, this, &UTurnComponent::Stop, Delay, false);
	}
	else
	{
		FinishTimer = Timers.SetTimerForNextTick(this, &UTurnComponent::Stop);
	}
	if (!bIsTransitioning)
	{
		OnTurnChanged.Broadcast();
	}
}

bool UTurnComponent::IsRunning() const
{
	return State.Order.IsValidIndex(State.CurrentIndex);
}

AActor* UTurnComponent::GetActiveParticipant() const
{
	AActor* Participant = IsRunning() && !bIsFinishing ? State.Order[State.CurrentIndex].Get() : nullptr;
	return IsValid(Participant) ? Participant : nullptr;
}

int32 UTurnComponent::GetTurnNumber() const
{
	return IsRunning() ? State.TurnNumber : 0;
}

int32 UTurnComponent::GetRound() const
{
	return IsRunning() ? State.Round : 0;
}
