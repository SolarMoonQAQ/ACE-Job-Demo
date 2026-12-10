#pragma once

#include "CoreMinimal.h"
#include "Engine/EngineTypes.h"
#include "ActorTargetSelector.generated.h"

class APlayerController;

struct FActorSelectionOptions
{
	TWeakObjectPtr<APlayerController> Player;
	ECollisionChannel TraceChannel = ECC_Visibility;
	TFunction<bool()> IsRequestValid;
	TFunction<bool(AActor*)> IsValidTarget;
};

UCLASS()
class UActorTargetSelector : public UObject
{
	GENERATED_BODY()

public:
	bool BeginSelection(FActorSelectionOptions Options, TFunction<void(AActor*)> OnConfirmed, TFunction<void()> OnCancelled);
	bool IsSelecting() const { return static_cast<bool>(ConfirmCallback); }
	AActor* UpdatePreview();
	AActor* PreviewAtScreenPosition(FVector2D Position) const;
	AActor* PreviewAlongRay(const FVector& Start, const FVector& End) const;
	bool Confirm(AActor* Target);
	void ConfirmUnderCursor();
	void Cancel();

private:
	void Reset();

	FActorSelectionOptions Config;
	TFunction<void(AActor*)> ConfirmCallback;
	TFunction<void()> CancelCallback;
};
