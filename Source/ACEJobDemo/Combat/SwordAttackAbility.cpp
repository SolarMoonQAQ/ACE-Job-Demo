#include "SwordAttackAbility.h"

#include "../Encounter/EncounterCameraComponent.h"
#include "../Encounter/EncounterPositionComponent.h"
#include "../Turn/TurnComponent.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimNotifyState_MeleeHitWindow.h"
#include "Animation/AnimMontage.h"
#include "CombatActionComponent.h"
#include "CombatAttributeSet.h"
#include "Components/SkeletalMeshComponent.h"
#include "Defense/CombatParryComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Feedback/CombatHitFeedback.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "LevelSequence.h"
#include "LevelSequencePlayer.h"
#include "Tasks/CombatAbilityTasks.h"

DEFINE_LOG_CATEGORY_STATIC(LogSwordAttack, Log, All);

namespace
{

	const UCombatActionComponent* FindCombatActions(const AActor* Avatar)
	{
		return IsValid(Avatar) ? Avatar->FindComponentByClass<UCombatActionComponent>() : nullptr;
	}
}

USwordAttackCost::USwordAttackCost()
{
	FGameplayModifierInfo& Cost = Modifiers.AddDefaulted_GetRef();
	Cost.Attribute = UCombatAttributeSet::GetActionPointsAttribute();
	Cost.ModifierOp = EGameplayModOp::Additive;
	Cost.ModifierMagnitude = FScalableFloat(-1.f);
}

USwordAttackDamage::USwordAttackDamage()
{
	FGameplayModifierInfo& Damage = Modifiers.AddDefaulted_GetRef();
	Damage.Attribute = UCombatAttributeSet::GetHealthAttribute();
	Damage.ModifierOp = EGameplayModOp::Additive;
	Damage.ModifierMagnitude = FScalableFloat(-25.f);
}

USwordAttackAbility::USwordAttackAbility()
{
	TargetType = ESkillTargetType::Actor;
	SkillName = NSLOCTEXT("CombatSkills", "Sword1", "Sword1");
	Shortcut = EKeys::One;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	CostGameplayEffectClass = USwordAttackCost::StaticClass();
}

bool USwordAttackAbility::IsValidSkillTarget_Implementation(const UCombatActionComponent* Combat,
	const AActor* Target) const
{
	return Combat && CanTarget(*Combat, Target);
}

bool USwordAttackAbility::CanTarget(const UCombatActionComponent& Combat, const AActor* Target)
{
	const UTurnComponent* Turn = Combat.GetTurnComponent();
	if (!IsValid(Target) || Target == Combat.GetOwner() || !Turn || !Turn->GetParticipants().Contains(Target))
	{
		return false;
	}

	const auto* TargetAbilitySystem = Target->FindComponentByClass<UAbilitySystemComponent>();
	return TargetAbilitySystem && TargetAbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) > 0.f;
}

bool USwordAttackAbility::CanActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	const FGameplayTagContainer* SourceTags, const FGameplayTagContainer* TargetTags,
	FGameplayTagContainer* OptionalRelevantTags) const
{
	const UCombatActionComponent* Combat = ActorInfo ? FindCombatActions(ActorInfo->AvatarActor.Get()) : nullptr;
	const UAbilitySystemComponent* AbilitySystem = ActorInfo ? ActorInfo->AbilitySystemComponent.Get() : nullptr;
	return Combat && Combat->IsTakingTurn() && AbilitySystem
		&& AbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) > 0.f
		&& AttackMontage && ActorInfo->GetAnimInstance()
		&& Super::CanActivateAbility(Handle, ActorInfo, SourceTags, TargetTags, OptionalRelevantTags);
}

void USwordAttackAbility::ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AActor* Avatar = ActorInfo->AvatarActor.Get();
	const UCombatActionComponent* Combat = FindCombatActions(Avatar);
	UTurnComponent* CurrentTurn = Combat ? Combat->GetTurnComponent() : nullptr;
	const USkeletalMeshComponent* Mesh = ActorInfo->SkeletalMeshComponent.Get();
	const USkeletalMesh* MeshAsset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	AActor* Target = TriggerEventData ? const_cast<AActor*>(TriggerEventData->Target.Get()) : nullptr;
	if (!CurrentTurn || !CanTarget(*Combat, Target) || !AttackMontage || !MeshAsset
		|| MeshAsset->GetSkeleton() != AttackMontage->GetSkeleton())
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	AttackTurn = CurrentTurn;
	AttackTurnNumber = CurrentTurn->GetTurnNumber();
	AttackTarget = Target;
	if (bMoveToAttackPosition)
	{
		EncounterPosition = UEncounterPositionComponent::GetOrAdd(*Avatar);
		CurrentTurn->SetTurnEndBlocked(true);
	}
	CurrentTurn->OnTurnChanged.AddUniqueDynamic(this, &USwordAttackAbility::OnAttackTurnChanged);
	if (AActor* TurnOwner = CurrentTurn->GetOwner())
	{
		TurnOwner->OnEndPlay.AddUniqueDynamic(this, &USwordAttackAbility::OnAttackActorEndPlay);
	}
	Target->OnEndPlay.AddUniqueDynamic(this, &USwordAttackAbility::OnAttackActorEndPlay);

	if (!bMoveToAttackPosition)
	{
		const FVector Direction = (Target->GetActorLocation() - Avatar->GetActorLocation()).GetSafeNormal2D();
		if (!Direction.IsNearlyZero())
		{
			Avatar->SetActorRotation(Direction.Rotation());
		}
		StartSwing();
		return;
	}

	auto* Approach = UCombatMoveTask::Approach(this, EncounterPosition.Get(), GetAttackPosition(*Target),
		PositionTolerance, Target);
	Approach->Completed.AddUObject(this, &USwordAttackAbility::StartSwing);
	Approach->Failed.AddUObject(this, &USwordAttackAbility::OnPhaseFailed);
	StartPhase(Approach);
}

bool USwordAttackAbility::IsAttackTurn() const
{
	const auto* Combat = FindCombatActions(GetAvatarActorFromActorInfo());
	return IsActive() && Combat && AttackTurn.IsValid() && Combat->GetTurnComponent() == AttackTurn.Get()
		&& AttackTurn->GetTurnNumber() == AttackTurnNumber && Combat->IsTakingTurn();
}

FVector USwordAttackAbility::GetAttackPosition(const AActor& Target) const
{
	const auto* Position = Target.FindComponentByClass<UEncounterPositionComponent>();
	const double Yaw = Position ? Position->GetStation().GetRotation().Rotator().Yaw : Target.GetActorRotation().Yaw;
	const FRotator TargetYaw(0., Yaw, 0.);
	return Target.GetActorLocation() + TargetYaw.RotateVector(TargetLocalOffset);
}

bool USwordAttackAbility::IsAtAttackPosition(const AActor& Attacker, const AActor& Target) const
{
	const FVector Offset = Attacker.GetActorLocation() - GetAttackPosition(Target);
	return Offset.SizeSquared2D() <= FMath::Square(PositionTolerance) && FMath::Abs(Offset.Z) <= 130.;
}

void USwordAttackAbility::StartPhase(UCombatPhaseTask* Task)
{
	PhaseTask = Task;
	Task->ReadyForActivation();
}

void USwordAttackAbility::StopPhase()
{
	if (UCombatPhaseTask* Task = PhaseTask.Get())
	{
		PhaseTask = nullptr;
		Task->EndTask();
	}
}

void USwordAttackAbility::StartSwing()
{
	const AActor* Avatar = GetAvatarActorFromActorInfo();
	const auto* Combat = FindCombatActions(Avatar);
	const AActor* Target = AttackTarget.Get();
	if (!IsAttackTurn() || !Combat || !CanTarget(*Combat, Target)
		|| (bMoveToAttackPosition && !IsAtAttackPosition(*Avatar, *Target))
		|| !CommitCheck(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo))
	{
		OnPhaseFailed();
		return;
	}

	FHitResult Hit;
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(SwordAttackApproach), false, Avatar);
	if (GetWorld()->LineTraceSingleByChannel(Hit, Avatar->GetActorLocation(),
		Target->GetActorLocation() + FVector(0., 0., 35.), ECC_Visibility, Query) && Hit.GetActor() != Target)
	{
		OnPhaseFailed();
		return;
	}

	auto* Swing = UCombatMontageTask::Play(this, AttackMontage, TAG_Combat_MeleeTrace, true);
	Swing->Started.AddUObject(this, &USwordAttackAbility::OnSwingStarted);
	Swing->GameplayEvent.AddUObject(this, &USwordAttackAbility::TraceMeleeWindow);
	Swing->Completed.AddUObject(this, &USwordAttackAbility::OnSwingCompleted);
	Swing->Failed.AddUObject(this, &USwordAttackAbility::OnPhaseFailed);
	StartPhase(Swing);
}

void USwordAttackAbility::OnSwingStarted()
{
	AActor* Attacker = GetAvatarActorFromActorInfo();
	const AActor* Target = AttackTarget.Get();
	if (AttackCameraSequence && IsValid(Attacker) && Target)
	{
		if (auto* Camera = Attacker->FindComponentByClass<UEncounterCameraComponent>())
		{
			AttackCameraPlayback = Camera->PlayAttackSequence(AttackCameraSequence, *Target);
		}
	}
}

void USwordAttackAbility::StopSwingCamera()
{
	if (ULevelSequencePlayer* Playback = AttackCameraPlayback.Get())
	{
		AttackCameraPlayback.Reset();
		if (AActor* Attacker = GetAvatarActorFromActorInfo(); IsValid(Attacker))
		{
			if (auto* Camera = Attacker->FindComponentByClass<UEncounterCameraComponent>())
			{
				Camera->StopAttackSequence(Playback);
			}
		}
	}
}

void USwordAttackAbility::OnAttackTurnChanged()
{
	if (!IsAttackTurn() && !(bReturning && CanReturnToStation()))
	{
		OnPhaseFailed();
	}
}

void USwordAttackAbility::OnAttackActorEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	if (AttackTurn.IsValid() && Actor == AttackTurn->GetOwner())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
	else if (!bReturning)
	{
		OnPhaseFailed();
	}
}

void USwordAttackAbility::EndAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayAbilityActivationInfo ActivationInfo, bool bReplicateEndAbility, bool bWasCancelled)
{
	StopSwingCamera();
	StopPhase();
	if (bMoveToAttackPosition && AttackTurn.IsValid() && AttackTurn->GetTurnNumber() == AttackTurnNumber)
	{
		AttackTurn->SetTurnEndBlocked(false);
	}
	EncounterPosition.Reset();
	bReturning = false;

	if (UTurnComponent* Turn = AttackTurn.Get())
	{
		Turn->OnTurnChanged.RemoveDynamic(this, &USwordAttackAbility::OnAttackTurnChanged);
		if (AActor* TurnOwner = Turn->GetOwner())
		{
			TurnOwner->OnEndPlay.RemoveDynamic(this, &USwordAttackAbility::OnAttackActorEndPlay);
		}
	}
	if (AActor* Target = AttackTarget.Get())
	{
		Target->OnEndPlay.RemoveDynamic(this, &USwordAttackAbility::OnAttackActorEndPlay);
	}
	AttackTarget.Reset();

	HitWindows.Reset();
	AttackTurn.Reset();
	AttackTurnNumber = 0;
	Super::EndAbility(Handle, ActorInfo, ActivationInfo, bReplicateEndAbility, bWasCancelled);
}

void USwordAttackAbility::TraceMeleeWindow(const FGameplayEventData& Event)
{
	const auto* Window = Cast<UAnimNotifyState_MeleeHitWindow>(Event.OptionalObject.Get());
	const auto* Mesh = GetCurrentActorInfo()->SkeletalMeshComponent.Get();
	AActor* Attacker = GetAvatarActorFromActorInfo();
	if (!Window || !Mesh || Event.OptionalObject2 != Mesh || Event.Instigator != Attacker ||
		Window->GetTypedOuter<UAnimMontage>() != AttackMontage)
	{
		return;
	}
	if (Event.EventTag == TAG_Combat_MeleeTrace_End)
	{
		HitWindows.Remove(Window);
		return;
	}

	const auto* Weapon = Attacker->FindComponentByClass<UMeleeWeaponComponent>();
	FMeleeBlade Blade;
	if (!IsAttackTurn() || !Weapon || !Weapon->GetBlade(Blade) || Window->Radius < 1.f)
	{
		return;
	}

	if (Event.EventTag == TAG_Combat_MeleeTrace_Begin)
	{
		HitWindows.Add(Window, FHitWindow{{}, Blade});
	}
	FHitWindow* State = HitWindows.Find(Window);
	if (!State)
	{
		return;
	}
	const FMeleeBlade PreviousBlade = State->PreviousBlade;
	State->PreviousBlade = Blade;
	const int32 Segments = FMath::Max(1, FMath::CeilToInt(FVector::Distance(Blade.Heel, Blade.Tip) / Window->Radius));
	const FCollisionShape Sample = FCollisionShape::MakeSphere(Window->Radius);
	const FCollisionQueryParams Query(SCENE_QUERY_STAT(SwordAttack), false, Attacker);
	TArray<FHitResult> Hits;
	TArray<FHitResult> SampleHits;
	for (int32 Index = 0; Index <= Segments; ++Index)
	{
		const double AlongBlade = static_cast<double>(Index) / Segments;
		GetWorld()->SweepMultiByObjectType(SampleHits,
			FMath::Lerp(PreviousBlade.Heel, PreviousBlade.Tip, AlongBlade), FMath::Lerp(Blade.Heel, Blade.Tip, AlongBlade),
			FQuat::Identity, FCollisionObjectQueryParams::AllObjects, Sample, Query);
		Hits.Append(SampleHits);
	}

	for (const FHitResult& Hit : Hits)
	{
		State = HitWindows.Find(Window);
		if (!State || !IsAttackTurn())
		{
			return;
		}
		AActor* Target = Hit.GetActor();
		if (!IsValid(Target) || !AttackTurn->GetParticipants().Contains(Target) || State->HitActors.Contains(Target))
		{
			continue;
		}
		auto* TargetAbilitySystem = Target->FindComponentByClass<UAbilitySystemComponent>();
		if (!TargetAbilitySystem || TargetAbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) <= 0.f)
		{
			continue;
		}
		auto Spec = MakeOutgoingGameplayEffectSpec(USwordAttackDamage::StaticClass());
		if (Spec.IsValid())
		{
			Spec.Data->GetContext().AddHitResult(Hit);
			Spec.Data->AddDynamicAssetTag(TAG_Combat_Damage_Parryable);
			State->HitActors.Add(Target);
			UE_LOG(LogSwordAttack, Verbose, TEXT("%s hit %s"), *Window->GetName(), *Target->GetName());
			GetAbilitySystemComponentFromActorInfo()->ApplyGameplayEffectSpecToTarget(*Spec.Data, TargetAbilitySystem);
			UCombatHitFeedback::PlayHitCameraShake(Attacker, Target);
		}
	}
}

void USwordAttackAbility::OnSwingCompleted()
{
	StopSwingCamera();
	ReturnToStation(false);
}

void USwordAttackAbility::OnPhaseFailed()
{
	StopSwingCamera();
	if (bReturning)
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, true);
	}
	else
	{
		ReturnToStation(true);
	}
}

bool USwordAttackAbility::CanReturnToStation() const
{
	const auto* System = GetAbilitySystemComponentFromActorInfo();
	const auto* Combat = FindCombatActions(GetAvatarActorFromActorInfo());
	return EncounterPosition.IsValid() && AttackTurn.IsValid() && Combat && Combat->GetTurnComponent() == AttackTurn.Get()
		&& AttackTurn->GetTurnNumber() == AttackTurnNumber && Combat->IsTakingTurn()
		&& System && System->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) > 0.f;
}

void USwordAttackAbility::ReturnToStation(bool bCancelled)
{
	StopPhase();
	if (!CanReturnToStation())
	{
		EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bCancelled);
		return;
	}

	bReturning = true;
	auto* Return = UCombatMoveTask::ReturnToStation(this, EncounterPosition.Get());
	Return->Completed.AddUObject(this, &USwordAttackAbility::OnReturned, bCancelled);
	Return->Failed.AddUObject(this, &USwordAttackAbility::OnPhaseFailed);
	StartPhase(Return);
}

void USwordAttackAbility::OnReturned(bool bCancelled)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bCancelled);
}
