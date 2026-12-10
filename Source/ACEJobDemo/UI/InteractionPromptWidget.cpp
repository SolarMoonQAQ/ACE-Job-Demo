#include "InteractionPromptWidget.h"

#include "../Interaction/InteractionComponent.h"
#include "Components/TextBlock.h"
#include "Engine/LocalPlayer.h"
#include "EnhancedInputSubsystems.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

void UInteractionPromptWidget::NativeConstruct()
{
	Super::NativeConstruct();

	InputSubsystem = ULocalPlayer::GetSubsystem<UEnhancedInputLocalPlayerSubsystem>(GetOwningLocalPlayer());
	if (auto* Input = InputSubsystem.Get())
	{
		Input->ControlMappingsRebuiltDelegate.AddUniqueDynamic(this, &UInteractionPromptWidget::RefreshKeyHint);
	}

	RefreshKeyHint();
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.AddUniqueDynamic(this, &UInteractionPromptWidget::BindInteractionPawn);
	}
	BindInteractionPawn(nullptr, GetOwningPlayerPawn());
}

void UInteractionPromptWidget::NativeDestruct()
{
	if (APlayerController* Player = GetOwningPlayer())
	{
		Player->OnPossessedPawnChanged.RemoveDynamic(this, &UInteractionPromptWidget::BindInteractionPawn);
	}
	if (UInteractionComponent* Previous = Interaction.Get())
	{
		Previous->OnInteractionTargetChanged.RemoveDynamic(this, &UInteractionPromptWidget::RefreshTargetVisibility);
	}
	Interaction.Reset();

	if (auto* Input = InputSubsystem.Get())
	{
		Input->ControlMappingsRebuiltDelegate.RemoveDynamic(this, &UInteractionPromptWidget::RefreshKeyHint);
	}
	InputSubsystem.Reset();

	Super::NativeDestruct();
}

void UInteractionPromptWidget::BindInteractionPawn(APawn*, APawn* NewPawn)
{
	if (UInteractionComponent* Previous = Interaction.Get())
	{
		Previous->OnInteractionTargetChanged.RemoveDynamic(this, &UInteractionPromptWidget::RefreshTargetVisibility);
	}

	UInteractionComponent* Current = NewPawn ? NewPawn->FindComponentByClass<UInteractionComponent>() : nullptr;
	Interaction = Current;
	if (Current)
	{
		Current->OnInteractionTargetChanged.AddUniqueDynamic(this, &UInteractionPromptWidget::RefreshTargetVisibility);
	}
	RefreshTargetVisibility(Current ? Current->GetCurrentTarget() : nullptr);
}

void UInteractionPromptWidget::RefreshTargetVisibility(UInteractableComponent* Target)
{
	const ESlateVisibility NewVisibility = Target ? ESlateVisibility::Visible : ESlateVisibility::Collapsed;
	if (GetVisibility() != NewVisibility)
	{
		SetVisibility(NewVisibility);
	}
}

void UInteractionPromptWidget::RefreshKeyHint() const
{
	if (!KeyText)
	{
		return;
	}

	FText KeyLabel = FText::GetEmpty();
	if (const auto* Input = InputSubsystem.Get(); Input && InteractAction)
	{
		const TArray<FKey> Keys = Input->QueryKeysMappedToAction(InteractAction);
		if (!Keys.IsEmpty())
		{
			KeyLabel = Keys[0].GetDisplayName(false);
		}
	}

	KeyText->SetText(KeyLabel);
}
