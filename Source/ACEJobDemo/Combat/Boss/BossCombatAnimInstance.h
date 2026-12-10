#pragma once

#include "Animation/AnimInstance.h"
#include "BossCombatAnimInstance.generated.h"

UCLASS(Blueprintable)
class UBossCombatAnimInstance : public UAnimInstance
{
	GENERATED_BODY()

public:
	virtual void NativeUpdateAnimation(float DeltaSeconds) override;

protected:
	UPROPERTY(BlueprintReadOnly, Transient, Category = "Locomotion")
	float GroundSpeed = 0.f;

	UPROPERTY(BlueprintReadOnly, Transient, Category = "Locomotion")
	bool bIsMoving = false;
};
