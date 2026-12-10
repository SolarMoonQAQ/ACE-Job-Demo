#include "EndTurnWidget.h"

#include "../../Turn/TurnComponent.h"
#include "Components/Button.h"
#include "GameFramework/Pawn.h"

void UEndTurnWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (UButton* Button = Cast<UButton>(GetRootWidget()))
	{
		Button->OnClicked.AddUniqueDynamic(this, &UEndTurnWidget::OnEndTurnClicked);
	}
}

void UEndTurnWidget::UpdateTurnVisibility(UTurnComponent* InTurn)
{
	Turn = InTurn;
	const APawn* LocalPawn = GetOwningPlayerPawn();
	const bool bInCombat = IsValid(LocalPawn) && InTurn && InTurn->IsRunning();
	SetVisibility(bInCombat ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	SetIsEnabled(bInCombat && InTurn->GetActiveParticipant() == LocalPawn && !InTurn->IsTurnEndBlocked());
}

void UEndTurnWidget::OnEndTurnClicked()
{
	UTurnComponent* CurrentTurn = Turn.Get();
	const APawn* Pawn = GetOwningPlayerPawn();
	if (CurrentTurn && IsValid(Pawn) && CurrentTurn->GetActiveParticipant() == Pawn)
	{
		CurrentTurn->EndTurn(CurrentTurn->GetTurnNumber());
	}
}
