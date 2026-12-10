#include "CombatAbilityTasks.h"

#include "../../Encounter/EncounterPositionComponent.h"
#include "../../Movement/PawnPathMoveComponent.h"
#include "Abilities/Tasks/AbilityTask_PlayMontageAndWait.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimMontage.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/Actor.h"

void UCombatPhaseTask::Finish(bool bSuccess)
{
	if (bFinished)
	{
		return;
	}
	bFinished = true;
	const bool bNotify = ShouldBroadcastAbilityTaskDelegates();
	EndTask();
	if (bNotify)
	{
		(bSuccess ? Completed : Failed).Broadcast();
	}
}

void UCombatPhaseTask::ExternalCancel()
{
	Finish(false);
}

void UCombatPhaseTask::OnDestroy(bool bAbilityEnded)
{
	bFinished = true;
	Super::OnDestroy(bAbilityEnded);
}

UCombatMoveTask* UCombatMoveTask::Approach(UGameplayAbility* Ability, UEncounterPositionComponent* InPosition,
	FVector InDestination, float InTolerance, AActor* InFaceTarget)
{
	auto* Task = NewAbilityTask<UCombatMoveTask>(Ability);
	Task->Position = InPosition;
	Task->Destination = InDestination;
	Task->Tolerance = InTolerance;
	Task->FaceTarget = InFaceTarget;
	Task->bRequireFacing = InFaceTarget != nullptr;
	Task->bTickingTask = true;
	return Task;
}

UCombatMoveTask* UCombatMoveTask::ReturnToStation(UGameplayAbility* Ability, UEncounterPositionComponent* InPosition)
{
	auto* Task = NewAbilityTask<UCombatMoveTask>(Ability);
	Task->Position = InPosition;
	Task->bReturning = true;
	Task->bTickingTask = true;
	return Task;
}

void UCombatMoveTask::Activate()
{
	auto* Movement = Position.Get();
	AActor* Avatar = GetAvatarActor();
	if (!Movement || !IsValid(Avatar) || Avatar != Movement->GetOwner() || Movement->IsMoving())
	{
		Finish(false);
		return;
	}

	PathMove = Avatar->FindComponentByClass<UPawnPathMoveComponent>();
	const TWeakObjectPtr<UCombatMoveTask> WeakThis(this);
	auto Arrived = [WeakThis](bool bArrived)
	{
		if (auto* Task = WeakThis.Get())
		{
			Task->OnMoveFinished(bArrived);
		}
	};
	if (bReturning)
	{
		bOwnsMove = true;
		Movement->ReturnToStation(MoveTemp(Arrived));
	}
	else if (HasReachedDestination())
	{
		OnMoveFinished(true);
	}
	else
	{
		bOwnsMove = Movement->MoveTo(Destination, Tolerance / 3.f, MoveTemp(Arrived));
		if (!bOwnsMove)
		{
			Finish(false);
		}
	}
}

bool UCombatMoveTask::HasReachedDestination() const
{
	const FVector Offset = GetAvatarActor()->GetActorLocation() - Destination;
	return Offset.SizeSquared2D() <= FMath::Square(Tolerance) && FMath::Abs(Offset.Z) <= 130.;
}

void UCombatMoveTask::OnMoveFinished(bool bArrived)
{
	bOwnsMove = false;
	if (!bArrived || bReturning || !bRequireFacing)
	{
		Finish(bArrived);
		return;
	}
	bTurning = true;
}

void UCombatMoveTask::TickTask(float DeltaTime)
{
	Super::TickTask(DeltaTime);
	AActor* Avatar = GetAvatarActor();
	const AActor* Target = FaceTarget.Get();
	auto* Movement = Position.Get();
	if (!IsValid(Avatar) || !Movement || (bRequireFacing && !Target))
	{
		Finish(false);
		return;
	}
	if (!bTurning)
	{
		return;
	}

	FacingTime += DeltaTime;
	if (!HasReachedDestination() || FacingTime > 1.5f)
	{
		Finish(false);
		return;
	}

	const FVector Direction = (Target->GetActorLocation() - Avatar->GetActorLocation()).GetSafeNormal2D();
	if (auto* Path = PathMove.Get())
	{
		Path->SetFacing(Direction);
		bControlsFacing = true;
	}
	else
	{
		Movement->FaceDirection(Direction, DeltaTime);
	}
	if ((Direction.IsNearlyZero() || FVector::DotProduct(Avatar->GetActorForwardVector().GetSafeNormal2D(), Direction) >= .99)
		&& Avatar->GetVelocity().SizeSquared2D() <= FMath::Square(20.))
	{
		Finish(true);
	}
}

void UCombatMoveTask::OnDestroy(bool bAbilityEnded)
{
	if (bControlsFacing && PathMove.IsValid())
	{
		PathMove->ClearFacing();
	}
	if (bOwnsMove && Position.IsValid())
	{
		Position->CancelMove();
	}
	Super::OnDestroy(bAbilityEnded);
}

UCombatMontageTask* UCombatMontageTask::Play(UGameplayAbility* Ability, UAnimMontage* InMontage,
	FGameplayTag EventTag, bool bInCommitOnPlay)
{
	auto* Task = NewAbilityTask<UCombatMontageTask>(Ability);
	Task->Montage = InMontage;
	Task->bCommitOnPlay = bInCommitOnPlay;
	if (EventTag.IsValid())
	{
		Task->EventTags.AddTag(EventTag);
	}
	return Task;
}

void UCombatMontageTask::Activate()
{
	auto* System = AbilitySystemComponent.Get();
	const auto* ActorInfo = Ability ? Ability->GetCurrentActorInfo() : nullptr;
	Mesh = ActorInfo ? ActorInfo->SkeletalMeshComponent.Get() : nullptr;
	if (!System || !Montage || !Mesh.IsValid() || !ActorInfo->GetAnimInstance())
	{
		Finish(false);
		return;
	}
	PreviousTickOption = Mesh->VisibilityBasedAnimTickOption;
	Mesh->VisibilityBasedAnimTickOption = EVisibilityBasedAnimTickOption::AlwaysTickPoseAndRefreshBones;
	if (!EventTags.IsEmpty())
	{
		EventBinding = System->AddGameplayEventTagContainerDelegate(EventTags,
			FGameplayEventTagMulticastDelegate::FDelegate::CreateUObject(this, &UCombatMontageTask::OnGameplayEvent));
	}

	Playback = UAbilityTask_PlayMontageAndWait::CreatePlayMontageAndWaitProxy(Ability, NAME_None, Montage);
	Playback->OnCompleted.AddDynamic(this, &UCombatMontageTask::OnMontageCompleted);
	Playback->OnCancelled.AddDynamic(this, &UCombatMontageTask::OnMontageFailed);
	Playback->OnInterrupted.AddDynamic(this, &UCombatMontageTask::OnMontageFailed);
	Playback->ReadyForActivation();
	if (IsFinished() || !ShouldBroadcastAbilityTaskDelegates())
	{
		return;
	}
	if (bCommitOnPlay && !Ability->CommitAbility(Ability->GetCurrentAbilitySpecHandle(),
		ActorInfo, Ability->GetCurrentActivationInfo()))
	{
		Finish(false);
		return;
	}
	if (!IsFinished())
	{
		bAcceptEvents = true;
		Started.Broadcast();
	}
}

void UCombatMontageTask::OnMontageCompleted()
{
	bPlaybackEnded = true;
	Finish(true);
}

void UCombatMontageTask::OnMontageFailed()
{
	bPlaybackEnded = true;
	Finish(false);
}

void UCombatMontageTask::OnGameplayEvent(FGameplayTag Tag, const FGameplayEventData* Event)
{
	if (bAcceptEvents && Event && ShouldBroadcastAbilityTaskDelegates())
	{
		FGameplayEventData Payload = *Event;
		Payload.EventTag = Tag;
		GameplayEvent.Broadcast(Payload);
	}
}

void UCombatMontageTask::OnDestroy(bool bAbilityEnded)
{
	bAcceptEvents = false;
	auto* System = AbilitySystemComponent.Get();
	if (System && EventBinding.IsValid())
	{
		System->RemoveGameplayEventTagContainerDelegate(EventTags, EventBinding);
	}
	if (Playback)
	{
		Playback->OnCompleted.RemoveDynamic(this, &UCombatMontageTask::OnMontageCompleted);
		Playback->OnCancelled.RemoveDynamic(this, &UCombatMontageTask::OnMontageFailed);
		Playback->OnInterrupted.RemoveDynamic(this, &UCombatMontageTask::OnMontageFailed);
		Playback->EndTask();
	}
	if (!bPlaybackEnded && System && System->GetAnimatingAbility() == Ability && System->GetCurrentMontage() == Montage)
	{
		System->CurrentMontageStop(.12f);
	}
	if (Mesh.IsValid() && PreviousTickOption.IsSet())
	{
		Mesh->VisibilityBasedAnimTickOption = PreviousTickOption.GetValue();
	}
	Super::OnDestroy(bAbilityEnded);
}

UCombatActorLifetimeTask* UCombatActorLifetimeTask::WaitForDestruction(UGameplayAbility* Ability,
	AActor* Actor, bool bInDestroyOnAbort)
{
	auto* Task = NewAbilityTask<UCombatActorLifetimeTask>(Ability);
	Task->ObservedActor = Actor;
	Task->bDestroyOnAbort = bInDestroyOnAbort;
	return Task;
}

void UCombatActorLifetimeTask::Activate()
{
	if (auto* Actor = ObservedActor.Get())
	{
		Actor->OnDestroyed.AddUniqueDynamic(this, &UCombatActorLifetimeTask::OnActorDestroyed);
	}
	else
	{
		Finish(false);
	}
}

void UCombatActorLifetimeTask::OnActorDestroyed(AActor* Actor)
{
	ObservedActor.Reset();
	Finish(true);
}

void UCombatActorLifetimeTask::OnDestroy(bool bAbilityEnded)
{
	if (AActor* Actor = ObservedActor.Get())
	{
		Actor->OnDestroyed.RemoveDynamic(this, &UCombatActorLifetimeTask::OnActorDestroyed);
		if (bDestroyOnAbort)
		{
			Actor->Destroy();
		}
	}
	Super::OnDestroy(bAbilityEnded);
}
