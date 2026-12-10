#include "FireballAbility.h"

#include "../../Turn/TurnComponent.h"
#include "../CombatActionComponent.h"
#include "../CombatAttributeSet.h"
#include "../Tasks/CombatAbilityTasks.h"
#include "AbilitySystemComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/World.h"
#include "FireballProjectile.h"
#include "GameFramework/Pawn.h"

UFireballCost::UFireballCost()
{
	FGameplayModifierInfo& Cost = Modifiers.AddDefaulted_GetRef();
	Cost.Attribute = UCombatAttributeSet::GetActionPointsAttribute();
	Cost.ModifierOp = EGameplayModOp::Additive;
	Cost.ModifierMagnitude = FScalableFloat(-1.f);
}

UFireballDamage::UFireballDamage()
{
	FGameplayModifierInfo& Damage = Modifiers.AddDefaulted_GetRef();
	Damage.Attribute = UCombatAttributeSet::GetHealthAttribute();
	Damage.ModifierOp = EGameplayModOp::Additive;
	Damage.ModifierMagnitude = FScalableFloat(-40.f);
}

UFireballAbility::UFireballAbility()
{
	TargetType = ESkillTargetType::Actor;
	SkillName = NSLOCTEXT("CombatSkills", "Fireball", "Fireball");
	Shortcut = EKeys::Two;
	InstancingPolicy = EGameplayAbilityInstancingPolicy::InstancedPerActor;
	NetExecutionPolicy = EGameplayAbilityNetExecutionPolicy::ServerOnly;
	CostGameplayEffectClass = UFireballCost::StaticClass();
}

bool UFireballAbility::IsValidSkillTarget_Implementation(const UCombatActionComponent* Combat, const AActor* Target) const
{
	if (!Super::IsValidSkillTarget_Implementation(Combat, Target))
	{
		return false;
	}
	const AActor* Caster = Combat->GetOwner();
	const auto* Turn = Combat->GetTurnComponent();
	const auto* TargetAbilitySystem = Target->FindComponentByClass<UAbilitySystemComponent>();
	return Target != Caster && Turn && Turn->GetParticipants().Contains(Target)
		&& TargetAbilitySystem && TargetAbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) > 0.f
		&& FVector::DistSquared(Caster->GetActorLocation(), Target->GetActorLocation()) <= FMath::Square(Range);
}

void UFireballAbility::ActivateAbility(FGameplayAbilitySpecHandle Handle, const FGameplayAbilityActorInfo* ActorInfo,
	FGameplayAbilityActivationInfo ActivationInfo, const FGameplayEventData* TriggerEventData)
{
	AActor* Caster = ActorInfo->AvatarActor.Get();
	auto* Combat = Caster ? Caster->FindComponentByClass<UCombatActionComponent>() : nullptr;
	const AActor* Target = TriggerEventData ? TriggerEventData->Target.Get() : nullptr;
	UAbilitySystemComponent* AbilitySystem = ActorInfo->AbilitySystemComponent.Get();
	if (!AbilitySystem || !Combat || !Combat->IsTakingTurn() || !IsValidSkillTarget(Combat, Target))
	{
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}

	UTurnComponent* Turn = Combat->GetTurnComponent();
	const int32 TurnNumber = Turn->GetTurnNumber();
	const FVector Origin = Caster->GetActorLocation() + FVector(0, 0, 35);
	FVector Impact = Target->GetActorLocation() + FVector(0, 0, 35);
	if (const USkeletalMeshComponent* Mesh = Target->FindComponentByClass<USkeletalMeshComponent>();
		Mesh && Mesh->DoesSocketExist(TEXT("spine_03")))
	{
		Impact = Mesh->GetSocketLocation(TEXT("spine_03"));
	}
	FGameplayEffectSpecHandle Damage = MakeOutgoingGameplayEffectSpec(UFireballDamage::StaticClass());
	FActorSpawnParameters Params;
	Params.Owner = Caster;
	Params.Instigator = Cast<APawn>(Caster);
	AFireballProjectile* Shot = Damage.IsValid()
		? GetWorld()->SpawnActor<AFireballProjectile>(AFireballProjectile::StaticClass(), Origin, FRotator::ZeroRotator, Params)
		: nullptr;
	if (!Shot || !CommitAbility(Handle, ActorInfo, ActivationInfo))
	{
		if (Shot)
		{
			Shot->Destroy();
		}
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	if (!IsActive() || Combat->GetTurnComponent() != Turn || Turn->GetTurnNumber() != TurnNumber)
	{
		Shot->Destroy();
		EndAbility(Handle, ActorInfo, ActivationInfo, true, true);
		return;
	}
	auto* Flight = UCombatActorLifetimeTask::WaitForDestruction(this, Shot, true);
	Flight->Completed.AddUObject(this, &UFireballAbility::OnProjectileFinished, false);
	Flight->Failed.AddUObject(this, &UFireballAbility::OnProjectileFinished, true);
	Flight->ReadyForActivation();
	if (!IsActive())
	{
		return;
	}
	Shot->Launch(*AbilitySystem, *Turn, Impact, MoveTemp(Damage), ProjectileMaterial);
}

void UFireballAbility::OnProjectileFinished(bool bFailed)
{
	EndAbility(CurrentSpecHandle, CurrentActorInfo, CurrentActivationInfo, true, bFailed);
}
