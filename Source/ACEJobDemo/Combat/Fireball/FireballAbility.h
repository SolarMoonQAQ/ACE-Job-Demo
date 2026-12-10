#pragma once

#include "../CombatSkillAbility.h"
#include "GameplayEffect.h"
#include "FireballAbility.generated.h"

class UMaterialInterface;

UCLASS()
class UFireballCost : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UFireballCost();
};

UCLASS()
class UFireballDamage : public UGameplayEffect
{
	GENERATED_BODY()
public:
	UFireballDamage();
};

UCLASS(Blueprintable)
class UFireballAbility : public UCombatSkillAbility
{
	GENERATED_BODY()

public:
	UFireballAbility();
	virtual bool IsValidSkillTarget_Implementation(const UCombatActionComponent* Combat, const AActor* Target) const override;

protected:
	virtual void ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
		FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData) override;
private:
	void OnProjectileFinished(bool bFailed);

	UPROPERTY(EditDefaultsOnly, Category = "Fireball")
	TObjectPtr<UMaterialInterface> ProjectileMaterial;

	UPROPERTY(EditDefaultsOnly, Category = "Fireball", meta = (ClampMin = "1"))
	float Range = 1800.f;

};
