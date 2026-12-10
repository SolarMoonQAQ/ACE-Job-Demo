#include "TurnUIComponent.h"

#include "../../Turn/TurnComponent.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "TurnHUDWidget.h"

void UTurnUIComponent::BeginPlay()
{
	Super::BeginPlay();

	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UTurnUIComponent::OnControllerChanged);
		UpdateWidget(Cast<APlayerController>(Pawn->GetController()));
	}
}

void UTurnUIComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UTurnUIComponent::OnControllerChanged);
	}
	RemoveWidget();
	CurrentTurn.Reset();

	Super::EndPlay(EndPlayReason);
}

void UTurnUIComponent::SetTurnComponent(UTurnComponent* Turn)
{
	CurrentTurn = Turn;
	if (const APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		UpdateWidget(Cast<APlayerController>(Pawn->GetController()));
	}
}

void UTurnUIComponent::OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	UpdateWidget(Cast<APlayerController>(NewController));
}

void UTurnUIComponent::UpdateWidget(APlayerController* Player)
{
	if (!IsValid(Player) || !Player->GetLocalPlayer())
	{
		RemoveWidget();
		return;
	}

	if (Widget && Widget->GetOwningPlayer() != Player)
	{
		RemoveWidget();
	}
	if (!Widget && TurnHUDClass)
	{
		Widget = CreateWidget<UTurnHUDWidget>(Player, TurnHUDClass);
	}
	if (Widget)
	{
		Widget->SetTurnComponent(CurrentTurn.Get());
		if (!Widget->IsInViewport())
		{
			Widget->AddToPlayerScreen();
		}
	}
}

void UTurnUIComponent::RemoveWidget()
{
	if (Widget)
	{
		Widget->SetTurnComponent(nullptr);
		Widget->RemoveFromParent();
		Widget = nullptr;
	}
}
