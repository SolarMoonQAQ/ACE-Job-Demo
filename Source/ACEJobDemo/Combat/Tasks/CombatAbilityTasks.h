#pragma once

#include "Abilities/Tasks/AbilityTask.h"
#include "Abilities/GameplayAbilityTypes.h"
#include "CombatAbilityTasks.generated.h"

class UAnimMontage;
class UAbilityTask_PlayMontageAndWait;
class UEncounterPositionComponent;
class UPawnPathMoveComponent;
class USkeletalMeshComponent;
enum class EVisibilityBasedAnimTickOption : uint8;

UCLASS(Abstract)
class UCombatPhaseTask : public UAbilityTask
{
	GENERATED_BODY()

public:
	FSimpleMulticastDelegate Completed;
	FSimpleMulticastDelegate Failed;

	virtual void ExternalCancel() override;

protected:
	void Finish(bool bSuccess);
	virtual void OnDestroy(bool bAbilityEnded) override;

private:
	bool bFinished = false;
};

UCLASS()
class UCombatMoveTask : public UCombatPhaseTask
{
	GENERATED_BODY()

public:
	static UCombatMoveTask* Approach(UGameplayAbility* Ability, UEncounterPositionComponent* Position,
		FVector Destination, float Tolerance, AActor* FaceTarget = nullptr);
	static UCombatMoveTask* ReturnToStation(UGameplayAbility* Ability, UEncounterPositionComponent* Position);

protected:
	virtual void Activate() override;
	virtual void TickTask(float DeltaTime) override;
	virtual void OnDestroy(bool bAbilityEnded) override;

private:
	void OnMoveFinished(bool bArrived);
	bool HasReachedDestination() const;

	TWeakObjectPtr<UEncounterPositionComponent> Position;
	TWeakObjectPtr<UPawnPathMoveComponent> PathMove;
	TWeakObjectPtr<AActor> FaceTarget;
	FVector Destination = FVector::ZeroVector;
	float Tolerance = 0.f;
	float FacingTime = 0.f;
	bool bReturning = false;
	bool bRequireFacing = false;
	bool bOwnsMove = false;
	bool bTurning = false;
	bool bControlsFacing = false;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatPhaseGameplayEvent, const FGameplayEventData&);

UCLASS()
class UCombatMontageTask : public UCombatPhaseTask
{
	GENERATED_BODY()

public:
	static UCombatMontageTask* Play(UGameplayAbility* Ability, UAnimMontage* Montage,
		FGameplayTag EventTag, bool bCommitOnPlay);
	FSimpleMulticastDelegate Started;
	FCombatPhaseGameplayEvent GameplayEvent;

protected:
	virtual void Activate() override;
	virtual void OnDestroy(bool bAbilityEnded) override;

private:
	UFUNCTION()
	void OnMontageCompleted();
	UFUNCTION()
	void OnMontageFailed();
	void OnGameplayEvent(FGameplayTag Tag, const FGameplayEventData* Event);

	UPROPERTY()
	TObjectPtr<UAnimMontage> Montage;
	UPROPERTY()
	TObjectPtr<UAbilityTask_PlayMontageAndWait> Playback;

	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	TOptional<EVisibilityBasedAnimTickOption> PreviousTickOption;
	FGameplayTagContainer EventTags;
	FDelegateHandle EventBinding;
	bool bCommitOnPlay = false;
	bool bAcceptEvents = false;
	bool bPlaybackEnded = false;
};

UCLASS()
class UCombatActorLifetimeTask : public UCombatPhaseTask
{
	GENERATED_BODY()

public:
	static UCombatActorLifetimeTask* WaitForDestruction(UGameplayAbility* Ability, AActor* Actor, bool bDestroyOnAbort);

protected:
	virtual void Activate() override;
	virtual void OnDestroy(bool bAbilityEnded) override;

private:
	UFUNCTION()
	void OnActorDestroyed(AActor* Actor);

	TWeakObjectPtr<AActor> ObservedActor;
	bool bDestroyOnAbort = false;
};
