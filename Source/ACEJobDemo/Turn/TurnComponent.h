#pragma once

#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "TurnState.h"
#include "TurnComponent.generated.h"

DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTurnChangedSignature);
DECLARE_DYNAMIC_MULTICAST_DELEGATE(FTurnLifecycleSignature);

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class UTurnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Turn")
	bool Start(const TArray<AActor*>& Order);

	UFUNCTION(BlueprintCallable, Category = "Turn")
	bool EndTurn(int32 ExpectedTurnNumber);

	UFUNCTION(BlueprintCallable, Category = "Turn")
	void Stop();

	void FinishAfter(float Delay);
	void SetTurnEndBlocked(bool bBlocked) { bTurnEndBlocked = bBlocked; }
	bool IsTurnEndBlocked() const { return bTurnEndBlocked; }

	UFUNCTION(BlueprintPure, Category = "Turn")
	bool IsRunning() const;

	UFUNCTION(BlueprintPure, Category = "Turn")
	AActor* GetActiveParticipant() const;

	UFUNCTION(BlueprintPure, Category = "Turn")
	int32 GetTurnNumber() const;

	UFUNCTION(BlueprintPure, Category = "Turn")
	int32 GetRound() const;

	const TArray<TObjectPtr<AActor>>& GetParticipants() const { return State.Order; }

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FTurnLifecycleSignature OnRoundStarted;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FTurnLifecycleSignature OnRoundEnded;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FTurnLifecycleSignature OnTurnStarted;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FTurnLifecycleSignature OnTurnEnded;

	UPROPERTY(BlueprintAssignable, Category = "Turn")
	FTurnChangedSignature OnTurnChanged;

private:
	UPROPERTY(Transient)
	FTurnState State;

	FTimerHandle FinishTimer;
	bool bIsTransitioning = false;
	bool bIsFinishing = false;
	bool bTurnEndBlocked = false;
};
