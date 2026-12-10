#pragma once

#include "GameFramework/Actor.h"
#include "GameplayEffectTypes.h"
#include "FireballProjectile.generated.h"

class UAbilitySystemComponent;
class UMaterialInterface;
class UStaticMeshComponent;
class UTurnComponent;

UCLASS()
class AFireballProjectile : public AActor
{
	GENERATED_BODY()

public:
	AFireballProjectile();
	void Launch(UAbilitySystemComponent& Source, UTurnComponent& InTurn, const FVector& TargetPoint,
		FGameplayEffectSpecHandle InDamage, UMaterialInterface* Material);

protected:
	virtual void Tick(float DeltaTime) override;

private:
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UStaticMeshComponent> Orb;

	TWeakObjectPtr<UAbilitySystemComponent> SourceAbilitySystem;
	TWeakObjectPtr<UTurnComponent> Turn;
	FGameplayEffectSpecHandle Damage;
	FVector Velocity = FVector::ZeroVector;
	int32 TurnNumber = 0;
};
