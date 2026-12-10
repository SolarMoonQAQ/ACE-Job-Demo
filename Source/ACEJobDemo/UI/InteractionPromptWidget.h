#pragma once

#include "Blueprint/UserWidget.h"
#include "InteractionPromptWidget.generated.h"

class APawn;
class UEnhancedInputLocalPlayerSubsystem;
class UInputAction;
class UInteractableComponent;
class UInteractionComponent;
class UTextBlock;

UCLASS()
class ACEJOBDEMO_API UInteractionPromptWidget : public UUserWidget
{
	GENERATED_BODY()

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> KeyText;

	UPROPERTY(EditDefaultsOnly, Category = "Interaction")
	TObjectPtr<UInputAction> InteractAction;

private:
	UFUNCTION()
	void RefreshKeyHint() const;

	UFUNCTION()
	void BindInteractionPawn(APawn* OldPawn, APawn* NewPawn);

	UFUNCTION()
	void RefreshTargetVisibility(UInteractableComponent* Target);

	TWeakObjectPtr<UEnhancedInputLocalPlayerSubsystem> InputSubsystem;
	TWeakObjectPtr<UInteractionComponent> Interaction;
};
