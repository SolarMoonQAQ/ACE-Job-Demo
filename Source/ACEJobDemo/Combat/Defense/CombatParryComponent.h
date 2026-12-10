#pragma once

#include "Components/ActorComponent.h"
#include "NativeGameplayTags.h"
#include "CombatParryComponent.generated.h"

class APlayerController;
class APawn;
class UAbilitySystemComponent;
class UAnimSequence;
class UCombatActionComponent;
class UInputComponent;
class UParticleSystem;
class USoundBase;
class UTurnComponent;
struct FActiveGameplayEffectsContainer;
struct FGameplayEffectSpec;

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combat_Damage_Parryable);

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class UCombatParryComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Combat|Parry")
	bool TryParry();

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	void SetInputController(APlayerController* Player);
	void OnParryPressed();
	void PlayParryAnimation();
	bool AllowIncomingEffect(const FActiveGameplayEffectsContainer& Effects, const FGameplayEffectSpec& Spec);

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Parry", meta = (ClampMin = "0.01", Units = "s"))
	float ParryWindow = 0.5f;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Parry")
	TObjectPtr<UAnimSequence> ParryAnimation;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Parry|Feedback")
	TObjectPtr<UParticleSystem> ParrySparks;

	UPROPERTY(EditDefaultsOnly, Category = "Combat|Parry|Feedback")
	TObjectPtr<USoundBase> ParryClang;

	UPROPERTY(Transient)
	TObjectPtr<UInputComponent> ParryInput;

	TWeakObjectPtr<APlayerController> InputController;
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<UCombatActionComponent> Combat;
	FDelegateHandle ApplicationQuery;

	TWeakObjectPtr<UTurnComponent> ArmedTurn;
	TWeakObjectPtr<AActor> ArmedAgainst;
	int32 ArmedTurnNumber = 0;
	double ParryExpiresAt = 0.;
};
