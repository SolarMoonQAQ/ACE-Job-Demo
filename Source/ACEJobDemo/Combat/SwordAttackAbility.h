#pragma once

#include "CombatSkillAbility.h"
#include "GameplayEffect.h"
#include "Weapon/MeleeWeaponComponent.h"
#include "SwordAttackAbility.generated.h"

class UAnimMontage;
class UAnimNotifyState_MeleeHitWindow;
class UCombatActionComponent;
class UCombatPhaseTask;
class UEncounterPositionComponent;
class ULevelSequence;
class ULevelSequencePlayer;
class UTurnComponent;

UCLASS()
class USwordAttackCost : public UGameplayEffect
{
	GENERATED_BODY()

public:
	USwordAttackCost();
};

UCLASS()
class USwordAttackDamage : public UGameplayEffect
{
	GENERATED_BODY()

public:
	USwordAttackDamage();
};

UCLASS(Abstract, Blueprintable)
class USwordAttackAbility : public UCombatSkillAbility
{
	GENERATED_BODY()

public:
	USwordAttackAbility();

	static bool CanTarget(const UCombatActionComponent& Combat, const AActor* Target);
	virtual bool IsValidSkillTarget_Implementation(const UCombatActionComponent* Combat, const AActor* Target) const override;
	virtual bool CanActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		const FGameplayTagContainer* SourceTags = nullptr, const FGameplayTagContainer* TargetTags = nullptr,
		FGameplayTagContainer* OptionalRelevantTags = nullptr) const override;

protected:
	virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;

	virtual void EndAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled) override;

private:
	bool IsAttackTurn() const;
	FVector GetAttackPosition(const AActor& Target) const;
	bool IsAtAttackPosition(const AActor& Attacker, const AActor& Target) const;
	void StartPhase(UCombatPhaseTask* Task);
	void StopPhase();
	void StartSwing();
	void OnSwingStarted();
	void OnSwingCompleted();
	void StopSwingCamera();
	void OnPhaseFailed();
	void OnReturned(bool bCancelled);
	void ReturnToStation(bool bCancelled);
	bool CanReturnToStation() const;

	UFUNCTION()
	void OnAttackTurnChanged();

	UFUNCTION()
	void OnAttackActorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	void TraceMeleeWindow(const FGameplayEventData& Event);

	UPROPERTY(EditDefaultsOnly, Category = "Sword Attack")
	TObjectPtr<UAnimMontage> AttackMontage;

	UPROPERTY(EditDefaultsOnly, Category = "Sword Attack|Camera")
	TObjectPtr<ULevelSequence> AttackCameraSequence;

	UPROPERTY(EditDefaultsOnly, Category = "Sword Attack|Approach")
	bool bMoveToAttackPosition = true;

	UPROPERTY(EditDefaultsOnly, Category = "Sword Attack|Approach")
	FVector TargetLocalOffset = FVector(100., 0., 0.);

	UPROPERTY(EditDefaultsOnly, Category = "Sword Attack|Approach", meta = (ClampMin = "5"))
	float PositionTolerance = 30.f;

	TWeakObjectPtr<UTurnComponent> AttackTurn;
	TWeakObjectPtr<AActor> AttackTarget;
	TWeakObjectPtr<UEncounterPositionComponent> EncounterPosition;
	TWeakObjectPtr<ULevelSequencePlayer> AttackCameraPlayback;
	UPROPERTY(Transient)
	TObjectPtr<UCombatPhaseTask> PhaseTask;
	bool bReturning = false;
	struct FHitWindow
	{
		TSet<TWeakObjectPtr<AActor>> HitActors;
		FMeleeBlade PreviousBlade;
	};
	TMap<const UAnimNotifyState_MeleeHitWindow*, FHitWindow> HitWindows;
	int32 AttackTurnNumber = 0;
};
