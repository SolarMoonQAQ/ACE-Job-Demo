#pragma once

#include "Components/SceneComponent.h"
#include "InteractableComponent.generated.h"

class UInteractionComponent;
class UTurnComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInteractionAccepted, AActor*, Interactor);

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ACEJOBDEMO_API UInteractableComponent : public USceneComponent
{
	GENERATED_BODY()

public:
	void SetTurnComponent(UTurnComponent* InTurn);
	void SetInteractionBlocked(bool bBlocked);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	bool bInteractionEnabled = true;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FText InteractionPrompt;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FInteractionAccepted OnInteracted;

	UFUNCTION(BlueprintPure, Category = "Interaction")
	bool CanInteract(const AActor* Interactor) const;

private:
	friend class UInteractionComponent;

	bool AcceptInteraction(AActor* Interactor);

	TWeakObjectPtr<UTurnComponent> Turn;
	bool bInteractionBlocked = false;
	bool bDispatchingInteraction = false;
};
