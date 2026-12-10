#include "BossTurnComponent.h"

#include "../../Turn/TurnComponent.h"
#include "../CombatActionComponent.h"
#include "../CombatAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "TimerManager.h"

UBossHealthEffect::UBossHealthEffect()
{
	FGameplayModifierInfo& Health = Modifiers.AddDefaulted_GetRef();
	Health.Attribute = UCombatAttributeSet::GetMaxHealthAttribute();
	Health.ModifierOp = EGameplayModOp::Additive;
	Health.ModifierMagnitude = FScalableFloat(100.f);
}

void UBossTurnComponent::SetTurn(UTurnComponent* InTurn)
{
	if (InTurn && Turn.Get() == InTurn)
	{
		return;
	}

	if (UTurnComponent* PreviousTurn = Turn.Get())
	{
		PreviousTurn->OnTurnChanged.RemoveDynamic(this, &UBossTurnComponent::OnTurnChanged);
		if (AActor* TurnOwner = PreviousTurn->GetOwner())
		{
			TurnOwner->OnEndPlay.RemoveDynamic(this, &UBossTurnComponent::OnTurnOwnerEndPlay);
		}
	}
	if (UAbilitySystemComponent* PreviousSystem = AbilitySystem.Get())
	{
		PreviousSystem->OnAbilityEnded.RemoveAll(this);
	}
	if (UWorld* World = GetWorld())
	{
		World->GetTimerManager().ClearTimer(QueuedAction);
	}
	Turn = InTurn;
	ActiveSkill = FGameplayAbilitySpecHandle();
	ActingTurnNumber = 0;
	AbilitySystem.Reset();
	if (InTurn && GetOwner()->HasAuthority())
	{
		AbilitySystem = GetOwner()->FindComponentByClass<UAbilitySystemComponent>();
		if (UAbilitySystemComponent* System = AbilitySystem.Get())
		{
			System->OnAbilityEnded.AddUObject(this, &UBossTurnComponent::OnAbilityEnded);
		}
		InTurn->OnTurnChanged.AddUniqueDynamic(this, &UBossTurnComponent::OnTurnChanged);
		if (AActor* TurnOwner = InTurn->GetOwner())
		{
			TurnOwner->OnEndPlay.AddUniqueDynamic(this, &UBossTurnComponent::OnTurnOwnerEndPlay);
		}
		ScheduleAction();
	}
}

void UBossTurnComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetTurn(nullptr);
	Super::EndPlay(EndPlayReason);
}

void UBossTurnComponent::OnTurnChanged()
{
	if (const UTurnComponent* CurrentTurn = Turn.Get(); CurrentTurn && !CurrentTurn->IsRunning())
	{
		RestoreAfterEncounter();
		return;
	}
	ScheduleAction();
}

void UBossTurnComponent::OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	if (EndPlayReason == EEndPlayReason::Destroyed && Actor != GetOwner())
	{
		RestoreAfterEncounter();
	}
	else
	{
		SetTurn(nullptr);
	}
}

void UBossTurnComponent::RestoreAfterEncounter()
{
	UAbilitySystemComponent* System = AbilitySystem.Get();
	SetTurn(nullptr);
	if (!IsValid(System) || !System->IsOwnerActorAuthoritative())
	{
		return;
	}

	const FGameplayAttribute HealthAttribute = UCombatAttributeSet::GetHealthAttribute();
	const float Health = System->GetNumericAttribute(HealthAttribute);
	const float MaxHealth = System->GetNumericAttribute(UCombatAttributeSet::GetMaxHealthAttribute());
	if (Health > 0.f && Health < MaxHealth)
	{
		System->SetNumericAttributeBase(HealthAttribute, MaxHealth);
	}
}

bool UBossTurnComponent::IsCurrentTurn() const
{
	return Turn.IsValid() && Turn->GetActiveParticipant() == GetOwner() && Turn->GetTurnNumber() == ActingTurnNumber;
}

void UBossTurnComponent::ScheduleAction()
{
	UTurnComponent* CurrentTurn = Turn.Get();
	if (!CurrentTurn || CurrentTurn->GetActiveParticipant() != GetOwner()
		|| CurrentTurn->GetTurnNumber() == ActingTurnNumber)
	{
		return;
	}

	ActingTurnNumber = CurrentTurn->GetTurnNumber();
	FTimerManager& Timers = GetWorld()->GetTimerManager();
	Timers.ClearTimer(QueuedAction);
	QueuedAction = Timers.SetTimerForNextTick(FTimerDelegate::CreateUObject(this, &UBossTurnComponent::UseSkill));
}

void UBossTurnComponent::UseSkill()
{
	if (!IsCurrentTurn())
	{
		return;
	}

	UAbilitySystemComponent* System = AbilitySystem.Get();
	UCombatActionComponent* Actions = GetOwner()->FindComponentByClass<UCombatActionComponent>();
	const FGameplayAbilitySpec* Spec = System && TurnSkill ? System->FindAbilitySpecFromClass(TurnSkill) : nullptr;
	if (Actions && Spec)
	{
		const FGameplayAbilitySpecHandle Handle = Spec->Handle;
		for (AActor* Target : Turn->GetParticipants())
		{
			if (Target != GetOwner() && Actions->TryActivateAbilityOnTarget(TurnSkill, Target))
			{
				const FGameplayAbilitySpec* Activated = System->FindAbilitySpecFromHandle(Handle);
				if (Activated && Activated->IsActive())
				{
					ActiveSkill = Handle;
					return;
				}
			}
		}
	}
	FinishTurn();
}

void UBossTurnComponent::OnAbilityEnded(const FAbilityEndedData& Ended)
{
	if (ActiveSkill.IsValid() && Ended.AbilitySpecHandle == ActiveSkill)
	{
		ActiveSkill = FGameplayAbilitySpecHandle();
		QueuedAction = GetWorld()->GetTimerManager().SetTimerForNextTick(
			FTimerDelegate::CreateUObject(this, &UBossTurnComponent::FinishTurn));
	}
}

void UBossTurnComponent::FinishTurn()
{
	if (IsCurrentTurn())
	{
		Turn->EndTurn(ActingTurnNumber);
	}
}
