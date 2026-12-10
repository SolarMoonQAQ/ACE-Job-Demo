#pragma once

#include "Animation/AnimNotifies/AnimNotifyState.h"
#include "NativeGameplayTags.h"
#include "AnimNotifyState_MeleeHitWindow.generated.h"

UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combat_MeleeTrace);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combat_MeleeTrace_Begin);
UE_DECLARE_GAMEPLAY_TAG_EXTERN(TAG_Combat_MeleeTrace_End);

UCLASS(meta = (DisplayName = "Melee Hit Window"))
class UAnimNotifyState_MeleeHitWindow : public UAnimNotifyState
{
	GENERATED_BODY()

public:
	virtual void NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, float Duration,
		const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyTick(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, float DeltaTime,
		const FAnimNotifyEventReference& EventReference) override;
	virtual void NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
		const FAnimNotifyEventReference& EventReference) override;

	UPROPERTY(EditAnywhere, Category = "Trace", meta = (ClampMin = "1"))
	float Radius = 10.f;

private:
	void SendTraceEvent(USkeletalMeshComponent* Mesh, const FGameplayTag& Tag);
};
