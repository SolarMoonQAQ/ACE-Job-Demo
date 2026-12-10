#pragma once

#include "Components/ActorComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "HitReactionComponent.generated.h"

class UAbilitySystemComponent;
class UAnimSequence;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class UHitReactionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UHitReactionComponent();
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	float PlayDeathAnimation();
	float PlayRecoveryAnimation(UAnimSequence* Sequence) const;
	void RestoreAnimationMode();

private:
	void OnHealthChanged(const FOnAttributeChangeData& Change) const;
	UAnimSequence* ChooseAnimation(const FVector& SourceDirection) const;
	float GetPlayRate(const FHitResult& Hit, const USkeletalMeshComponent& Mesh) const;
	float PlayOneShot(USkeletalMeshComponent& Mesh, UAnimSequence* Sequence) const;

	UPROPERTY(EditDefaultsOnly, Category = "Hit Reaction")
	TObjectPtr<UAnimSequence> Front;

	UPROPERTY(EditDefaultsOnly, Category = "Hit Reaction")
	TObjectPtr<UAnimSequence> Back;

	UPROPERTY(EditDefaultsOnly, Category = "Hit Reaction")
	TObjectPtr<UAnimSequence> Left;

	UPROPERTY(EditDefaultsOnly, Category = "Hit Reaction")
	TObjectPtr<UAnimSequence> Right;

	UPROPERTY(EditDefaultsOnly, Category = "Hit Reaction")
	TObjectPtr<UAnimSequence> DeathAnimation;

	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TOptional<EAnimationMode::Type> AnimationModeBeforeDeath;
};
