#include "InteractableComponent.h"

#include "../Turn/TurnComponent.h"
#include "GameFramework/Actor.h"
#include "Templates/UnrealTemplate.h"

void UInteractableComponent::SetTurnComponent(UTurnComponent* InTurn)
{
	Turn = InTurn;
}

void UInteractableComponent::SetInteractionBlocked(bool bBlocked)
{
	bInteractionBlocked = bBlocked;
}

bool UInteractableComponent::CanInteract(const AActor* Interactor) const
{
	const AActor* Owner = GetOwner();
	const UTurnComponent* CurrentTurn = Turn.Get();
	return bInteractionEnabled && !bInteractionBlocked && (!CurrentTurn || !CurrentTurn->IsRunning())
		&& !bDispatchingInteraction && IsValid(Owner) &&
		IsValid(Interactor) && Interactor != Owner;
}

bool UInteractableComponent::AcceptInteraction(AActor* Interactor)
{
	if (!CanInteract(Interactor))
	{
		return false;
	}

	TGuardValue DispatchGuard(bDispatchingInteraction, true);
	OnInteracted.Broadcast(Interactor);
	return true;
}
