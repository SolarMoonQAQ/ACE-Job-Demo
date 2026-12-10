#pragma once

#include "Components/ActorComponent.h"
#include "GameplayAbilitySpecHandle.h"
#include "CombatActionComponent.generated.h"

class UTurnComponent;
class UActorTargetSelector;
class APlayerController;
class UAbilitySystemComponent;
class UCombatSkillAbility;
class UGameplayAbility;
class UGameplayEffect;
struct FOnAttributeChangeData;

DECLARE_MULTICAST_DELEGATE_OneParam(FCombatDefeated, float);

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class UCombatActionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UAbilitySystemComponent* GetAbilitySystem() const;
	void SetTurnComponent(UTurnComponent* InTurn);
	UTurnComponent* GetTurnComponent() const;
	bool IsTakingTurn() const;
	void RestoreAfterDefeat();
	FCombatDefeated OnDefeated;
	bool CanRequestSkill(FGameplayAbilitySpecHandle Handle) const;
	bool RequestSkill(FGameplayAbilitySpecHandle Handle, APlayerController* Player, UActorTargetSelector* Selector);

	UFUNCTION(BlueprintCallable, Category = "Combat")
	bool TryActivateAbilityOnTarget(TSubclassOf<UGameplayAbility> Ability, AActor* Target);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	struct FSkillRequest
	{
		FGuid Id;
		FGameplayAbilitySpecHandle Handle;
		TWeakObjectPtr<UTurnComponent> Turn;
		int32 TurnNumber = 0;
		TWeakObjectPtr<UActorTargetSelector> Selector;
	};

	const UCombatSkillAbility* FindSkill(FGameplayAbilitySpecHandle Handle) const;
	bool IsCurrentRequest(FGuid Id) const;
	bool ConfirmSkill(FGuid Id, AActor* Target);
	bool ActivateOnTarget(FGameplayAbilitySpecHandle Handle, AActor* Target);
	void CancelSkillRequest();
	void OnHealthChanged(const FOnAttributeChangeData& Change);
	bool IsDefeated() const;
	void SetInteractionBlocked(bool bBlocked) const;

	UFUNCTION()
	void OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type Reason);

	UFUNCTION()
	void RefreshTurn();

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TArray<TSubclassOf<UGameplayAbility>> StartingAbilities;

	UPROPERTY(EditDefaultsOnly, Category = "Combat")
	TArray<TSubclassOf<UGameplayEffect>> StartingEffects;

	UPROPERTY(Transient)
	TObjectPtr<UAbilitySystemComponent> AbilitySystem;

	TWeakObjectPtr<UTurnComponent> Turn;
	FSkillRequest PendingSkill;
	int32 RefreshedTurnNumber = 0;
};
