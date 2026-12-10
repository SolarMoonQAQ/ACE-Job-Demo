#include "AnimNotifyState_MeleeHitWindow.h"

#include "Abilities/GameplayAbilityTypes.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_Combat_MeleeTrace, "Event.Combat.MeleeTrace");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combat_MeleeTrace_Begin, "Event.Combat.MeleeTrace.Begin");
UE_DEFINE_GAMEPLAY_TAG(TAG_Combat_MeleeTrace_End, "Event.Combat.MeleeTrace.End");

void UAnimNotifyState_MeleeHitWindow::NotifyBegin(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, float Duration,
	const FAnimNotifyEventReference& EventReference)
{
	SendTraceEvent(Mesh, TAG_Combat_MeleeTrace_Begin);
}

void UAnimNotifyState_MeleeHitWindow::NotifyTick(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation, float DeltaTime,
	const FAnimNotifyEventReference& EventReference)
{
	SendTraceEvent(Mesh, TAG_Combat_MeleeTrace);
}

void UAnimNotifyState_MeleeHitWindow::NotifyEnd(USkeletalMeshComponent* Mesh, UAnimSequenceBase* Animation,
	const FAnimNotifyEventReference& EventReference)
{
	SendTraceEvent(Mesh, TAG_Combat_MeleeTrace_End);
}

void UAnimNotifyState_MeleeHitWindow::SendTraceEvent(USkeletalMeshComponent* Mesh, const FGameplayTag& Tag)
{
	AActor* Owner = Mesh ? Mesh->GetOwner() : nullptr;
	if (IsValid(Owner) && Owner->HasAuthority() && Owner->GetWorld() && Owner->GetWorld()->IsGameWorld())
	{
		if (UAbilitySystemComponent* AbilitySystem = Owner->FindComponentByClass<UAbilitySystemComponent>())
		{
			FGameplayEventData Event;
			Event.EventTag = Tag;
			Event.Instigator = Owner;
			Event.OptionalObject = this;
			Event.OptionalObject2 = Mesh;
			AbilitySystem->HandleGameplayEvent(Tag, &Event);
		}
	}
}
