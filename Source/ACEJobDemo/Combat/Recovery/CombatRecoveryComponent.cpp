#include "CombatRecoveryComponent.h"

#include "../CombatActionComponent.h"
#include "../Reaction/HitReactionComponent.h"
#include "Engine/World.h"
#include "TimerManager.h"

void UCombatRecoveryComponent::BeginPlay()
{
	Super::BeginPlay();

	if (GetOwner()->HasAuthority())
	{
		Combat = GetOwner()->FindComponentByClass<UCombatActionComponent>();
		if (UCombatActionComponent* Actions = Combat.Get())
		{
			Actions->OnDefeated.AddUObject(this, &UCombatRecoveryComponent::ScheduleRecovery);
		}
	}
}

void UCombatRecoveryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UCombatActionComponent* Actions = Combat.Get())
	{
		Actions->OnDefeated.RemoveAll(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(RecoveryTimer);
	}
	Super::EndPlay(EndPlayReason);
}

void UCombatRecoveryComponent::ScheduleRecovery(const float DeathAnimationDuration)
{
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	const float Delay = DeathAnimationDuration + FMath::Max(0.f, RecoveryDelay);
	if (Delay > 0.f)
	{
		Timers.SetTimer(RecoveryTimer, this, &UCombatRecoveryComponent::BeginRecovery, Delay, false);
	}
	else
	{
		Timers.ClearTimer(RecoveryTimer);
		RecoveryTimer = Timers.SetTimerForNextTick(this, &UCombatRecoveryComponent::BeginRecovery);
	}
}

void UCombatRecoveryComponent::BeginRecovery()
{
	const auto* Reaction = GetOwner()->FindComponentByClass<UHitReactionComponent>();
	const float Duration = Reaction ? Reaction->PlayRecoveryAnimation(GetUpAnimation) : 0.f;
	if (Duration > 0.f)
	{
		GetWorld()->GetTimerManager().SetTimer(RecoveryTimer, this, &UCombatRecoveryComponent::FinishRecovery, Duration, false);
	}
	else
	{
		FinishRecovery();
	}
}

void UCombatRecoveryComponent::FinishRecovery()
{
	if (auto* Reaction = GetOwner()->FindComponentByClass<UHitReactionComponent>())
	{
		Reaction->RestoreAnimationMode();
	}
	if (UCombatActionComponent* Actions = Combat.Get())
	{
		Actions->RestoreAfterDefeat();
	}
}
