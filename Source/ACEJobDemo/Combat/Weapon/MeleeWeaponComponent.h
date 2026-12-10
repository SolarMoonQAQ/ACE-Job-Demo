#pragma once

#include "Components/ActorComponent.h"
#include "MeleeWeaponComponent.generated.h"

class UStaticMesh;
class UStaticMeshComponent;
class USkeletalMeshComponent;

struct FMeleeBlade
{
	FVector Heel = FVector::ZeroVector;
	FVector Tip = FVector::ZeroVector;
};

UCLASS(ClassGroup = (Combat), meta = (BlueprintSpawnableComponent))
class UMeleeWeaponComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	bool GetBlade(FMeleeBlade& Blade) const;

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	TObjectPtr<UStaticMesh> WeaponMesh;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FName GripSocket = TEXT("hand_r");

	UPROPERTY(EditDefaultsOnly, Category = "Weapon")
	FTransform GripTransform;

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Blade")
	FVector BladeHeel = FVector(0., 29., 0.);

	UPROPERTY(EditDefaultsOnly, Category = "Weapon|Blade")
	FVector BladeTip = FVector(0., 167., 0.);

	UPROPERTY(Transient)
	TObjectPtr<UStaticMeshComponent> WeaponVisual;

	TWeakObjectPtr<USkeletalMeshComponent> CharacterMesh;
};
