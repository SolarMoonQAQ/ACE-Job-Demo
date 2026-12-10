#include "EncounterLibrary.h"

#include "EncounterCameraComponent.h"
#include "EncounterPositionComponent.h"
#include "../Combat/Boss/BossTurnComponent.h"
#include "../Combat/CombatActionComponent.h"
#include "../Interaction/InteractableComponent.h"
#include "../Interaction/InteractionComponent.h"
#include "../Turn/TurnComponent.h"
#include "../UI/Turn/EnemyHealthBarComponent.h"
#include "../UI/Turn/TurnUIComponent.h"
#include "GameFramework/Actor.h"

bool UEncounterLibrary::StartEncounter(UTurnComponent* Turn, const TArray<AActor*>& Order)
{
	const TSet Participants(Order);
	for (const AActor* Participant : Participants)
	{
		const auto* Combat = IsValid(Participant) ? Participant->FindComponentByClass<UCombatActionComponent>() : nullptr;
		const UTurnComponent* CurrentTurn = Combat ? Combat->GetTurnComponent() : nullptr;
		if (CurrentTurn && CurrentTurn->IsRunning())
		{
			return false;
		}
	}
	if (!IsValid(Turn) || Turn->IsRunning() || !UEncounterPositionComponent::PlaceParticipants(Order) || !Turn->Start(Order))
	{
		return false;
	}

	for (const AActor* Participant : Participants)
	{
		if (!IsValid(Participant))
		{
			continue;
		}

		if (UCombatActionComponent* Combat = Participant->FindComponentByClass<UCombatActionComponent>())
		{
			Combat->SetTurnComponent(Turn);
		}
		if (UBossTurnComponent* Boss = Participant->FindComponentByClass<UBossTurnComponent>())
		{
			Boss->SetTurn(Turn);
		}

		const TInlineComponentArray<UInteractableComponent*> Interactables(Participant);
		for (UInteractableComponent* Interactable : Interactables)
		{
			Interactable->SetTurnComponent(Turn);
		}

		const TInlineComponentArray<UInteractionComponent*> Interactions(Participant);
		for (UInteractionComponent* Interaction : Interactions)
		{
			Interaction->SetTurnComponent(Turn);
		}

		if (UTurnUIComponent* TurnUI = Participant->FindComponentByClass<UTurnUIComponent>())
		{
			TurnUI->SetTurnComponent(Turn);
		}
		if (auto* HealthBar = Participant->FindComponentByClass<UEnemyHealthBarComponent>())
		{
			HealthBar->SetTurnComponent(Turn);
		}
		if (UEncounterCameraComponent* Camera = Participant->FindComponentByClass<UEncounterCameraComponent>())
		{
			Camera->SetTurnComponent(Turn);
		}
	}

	return true;
}
