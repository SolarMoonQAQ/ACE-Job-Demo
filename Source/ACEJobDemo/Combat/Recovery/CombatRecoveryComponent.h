#pragma once

#include "Components/ActorComponent.h"
#include "Engine/TimerHandle.h"
#include "CombatRecoveryComponent.generated.h"

class UAnimSequence;
class UCombatActionComponent;

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class UCombatRecoveryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	void ScheduleRecovery(float DeathAnimationDuration);
	void BeginRecovery();
	void FinishRecovery();

	UPROPERTY(EditDefaultsOnly, Category = "Recovery", meta = (ClampMin = "0", Units = "s"))
	float RecoveryDelay = 5.f;

	UPROPERTY(EditDefaultsOnly, Category = "Recovery")
	TObjectPtr<UAnimSequence> GetUpAnimation;

	TWeakObjectPtr<UCombatActionComponent> Combat;
	FTimerHandle RecoveryTimer;
};
