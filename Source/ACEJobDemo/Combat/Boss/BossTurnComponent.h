#pragma once

#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "GameplayEffect.h"
#include "TimerManager.h"
#include "BossTurnComponent.generated.h"

class UAbilitySystemComponent;
class UGameplayAbility;
class UTurnComponent;
struct FAbilityEndedData;

UCLASS()
class UBossHealthEffect : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UBossHealthEffect();
};

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class UBossTurnComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetTurn(UTurnComponent* InTurn);

protected:
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnTurnChanged();

	UFUNCTION()
	void OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	void RestoreAfterEncounter();
	void ScheduleAction();
	void UseSkill();
	void OnAbilityEnded(const FAbilityEndedData& Ended);
	void FinishTurn();
	bool IsCurrentTurn() const;

	UPROPERTY(EditDefaultsOnly, Category = "Boss")
	TSubclassOf<UGameplayAbility> TurnSkill;

	TWeakObjectPtr<UTurnComponent> Turn;
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	FGameplayAbilitySpecHandle ActiveSkill;
	FTimerHandle QueuedAction;
	int32 ActingTurnNumber = 0;
};
