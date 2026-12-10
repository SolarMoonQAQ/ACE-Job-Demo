#include "CombatActionComponent.h"

#include "../Interaction/InteractableComponent.h"
#include "../Interaction/InteractionComponent.h"
#include "../Movement/PawnPathMoveComponent.h"
#include "../Turn/TurnComponent.h"
#include "../Selection/ActorTargetSelector.h"
#include "Abilities/GameplayAbility.h"
#include "AbilitySystemComponent.h"
#include "CombatAttributeSet.h"
#include "CombatSkillAbility.h"
#include "GameFramework/Actor.h"
#include "GameFramework/PlayerController.h"
#include "Reaction/HitReactionComponent.h"

void UCombatActionComponent::BeginPlay()
{
	Super::BeginPlay();

	AActor* Owner = GetOwner();
	AbilitySystem = Owner->FindComponentByClass<UAbilitySystemComponent>();
	if (!AbilitySystem)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s requires an AbilitySystemComponent on %s"), *GetName(), *Owner->GetName());
		return;
	}

	const UCombatAttributeSet* Attributes = AbilitySystem->AddSet<UCombatAttributeSet>();
	AbilitySystem->InitAbilityActorInfo(Owner, Owner);
	if (AbilitySystem->IsOwnerActorAuthoritative())
	{
		for (const TSubclassOf<UGameplayEffect>& Effect : StartingEffects)
		{
			if (const UGameplayEffect* Defaults = Effect.GetDefaultObject())
			{
				AbilitySystem->ApplyGameplayEffectToSelf(Defaults, 1.f, AbilitySystem->MakeEffectContext());
			}
		}
		AbilitySystem->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(), Attributes->GetMaxHealth());
		AbilitySystem->SetNumericAttributeBase(UCombatAttributeSet::GetActionPointsAttribute(), Attributes->GetMaxActionPoints());
		for (const TSubclassOf<UGameplayAbility>& Ability : StartingAbilities)
		{
			if (Ability)
			{
				AbilitySystem->GiveAbility(FGameplayAbilitySpec(Ability));
			}
		}
	}
	AbilitySystem->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute())
		.AddUObject(this, &UCombatActionComponent::OnHealthChanged);
}

void UCombatActionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (AbilitySystem)
	{
		AbilitySystem->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute()).RemoveAll(this);
	}
	SetTurnComponent(nullptr);
	AbilitySystem = nullptr;
	Super::EndPlay(EndPlayReason);
}

UAbilitySystemComponent* UCombatActionComponent::GetAbilitySystem() const
{
	return AbilitySystem.Get();
}

void UCombatActionComponent::SetTurnComponent(UTurnComponent* InTurn)
{
	if (Turn != InTurn)
	{
		CancelSkillRequest();
		if (UTurnComponent* Previous = Turn.Get())
		{
			Previous->OnTurnChanged.RemoveDynamic(this, &UCombatActionComponent::RefreshTurn);
			if (AActor* Owner = Previous->GetOwner())
			{
				Owner->OnEndPlay.RemoveDynamic(this, &UCombatActionComponent::OnTurnOwnerEndPlay);
			}
		}
		Turn = InTurn;
		RefreshedTurnNumber = 0;
		if (InTurn)
		{
			InTurn->OnTurnChanged.AddUniqueDynamic(this, &UCombatActionComponent::RefreshTurn);
			if (AActor* Owner = InTurn->GetOwner())
			{
				Owner->OnEndPlay.AddUniqueDynamic(this, &UCombatActionComponent::OnTurnOwnerEndPlay);
			}
		}
	}
	RefreshTurn();
}

UTurnComponent* UCombatActionComponent::GetTurnComponent() const
{
	return Turn.Get();
}

bool UCombatActionComponent::IsTakingTurn() const
{
	const UTurnComponent* CurrentTurn = Turn.Get();
	return CurrentTurn && CurrentTurn->GetActiveParticipant() == GetOwner();
}

bool UCombatActionComponent::IsDefeated() const
{
	return AbilitySystem && AbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) <= 0.f;
}

void UCombatActionComponent::OnHealthChanged(const FOnAttributeChangeData& Change)
{
	if (Change.OldValue <= 0.f || Change.NewValue > 0.f)
	{
		return;
	}

	SetInteractionBlocked(true);
	auto* HitReaction = GetOwner()->FindComponentByClass<UHitReactionComponent>();
	const float DeathDuration = HitReaction ? HitReaction->PlayDeathAnimation() : 0.f;
	if (UTurnComponent* CurrentTurn = Turn.Get(); CurrentTurn && GetOwner()->HasAuthority())
	{
		CurrentTurn->FinishAfter(DeathDuration);
	}
	RefreshTurn();
	OnDefeated.Broadcast(DeathDuration);
}

void UCombatActionComponent::RestoreAfterDefeat()
{
	if (!AbilitySystem || !AbilitySystem->IsOwnerActorAuthoritative())
	{
		return;
	}

	const float MaxHealth = AbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetMaxHealthAttribute());
	if (MaxHealth > 0.f)
	{
		AbilitySystem->SetNumericAttributeBase(UCombatAttributeSet::GetHealthAttribute(), MaxHealth);
		SetInteractionBlocked(IsDefeated());
		RefreshTurn();
	}
}

void UCombatActionComponent::SetInteractionBlocked(const bool bBlocked) const
{
	for (UInteractableComponent* Interactable : TInlineComponentArray<UInteractableComponent*>(GetOwner()))
	{
		Interactable->SetInteractionBlocked(bBlocked);
	}
	for (UInteractionComponent* Interaction : TInlineComponentArray<UInteractionComponent*>(GetOwner()))
	{
		Interaction->SetInteractionBlocked(bBlocked);
	}
}

bool UCombatActionComponent::TryActivateAbilityOnTarget(TSubclassOf<UGameplayAbility> Ability, AActor* Target)
{
	const FGameplayAbilitySpec* Spec = Ability && AbilitySystem ? AbilitySystem->FindAbilitySpecFromClass(Ability) : nullptr;
	if (!Spec || Spec->IsActive() || !IsValid(Target))
	{
		return false;
	}
	if (const auto* Skill = Cast<UCombatSkillAbility>(Spec->Ability))
	{
		if (Skill->GetTargetType() != ESkillTargetType::Actor || !CanRequestSkill(Spec->Handle)
			|| !Skill->IsValidSkillTarget(this, Target))
		{
			return false;
		}
	}
	return ActivateOnTarget(Spec->Handle, Target);
}

bool UCombatActionComponent::ActivateOnTarget(FGameplayAbilitySpecHandle Handle, AActor* Target)
{
	if (!AbilitySystem || !AbilitySystem->AbilityActorInfo.IsValid())
	{
		return false;
	}
	FGameplayEventData Event;
	Event.Instigator = AbilitySystem->GetAvatarActor();
	Event.Target = Target;
	return AbilitySystem->TriggerAbilityFromGameplayEvent(
		Handle, AbilitySystem->AbilityActorInfo.Get(), FGameplayTag(), &Event, *AbilitySystem);
}

const UCombatSkillAbility* UCombatActionComponent::FindSkill(FGameplayAbilitySpecHandle Handle) const
{
	const FGameplayAbilitySpec* Spec = AbilitySystem ? AbilitySystem->FindAbilitySpecFromHandle(Handle) : nullptr;
	return Spec ? Cast<UCombatSkillAbility>(Spec->Ability) : nullptr;
}

bool UCombatActionComponent::CanRequestSkill(FGameplayAbilitySpecHandle Handle) const
{
	const FGameplayAbilitySpec* Spec = AbilitySystem ? AbilitySystem->FindAbilitySpecFromHandle(Handle) : nullptr;
	return AbilitySystem && AbilitySystem->IsOwnerActorAuthoritative() && IsTakingTurn()
		&& !Turn->IsTurnEndBlocked()
		&& AbilitySystem->AbilityActorInfo.IsValid()
		&& !IsDefeated()
		&& Spec && !Spec->IsActive() && Spec->Ability && Spec->Ability->IsA<UCombatSkillAbility>()
		&& Spec->Ability->CanActivateAbility(Handle, AbilitySystem->AbilityActorInfo.Get());
}

bool UCombatActionComponent::RequestSkill(FGameplayAbilitySpecHandle Handle, APlayerController* Player,
	UActorTargetSelector* Selector)
{
	if (!CanRequestSkill(Handle))
	{
		return false;
	}

	const auto TargetType = FindSkill(Handle)->GetTargetType();
	if (TargetType == ESkillTargetType::Actor &&
		(!IsValid(Player) || Player->GetPawn() != AbilitySystem->GetAvatarActor() || !IsValid(Selector)))
	{
		return false;
	}

	CancelSkillRequest();
	const FGuid Id = FGuid::NewGuid();
	PendingSkill = {Id, Handle, Turn, Turn->GetTurnNumber(), nullptr};
	if (TargetType != ESkillTargetType::Actor)
	{
		return ConfirmSkill(Id, TargetType == ESkillTargetType::Self ? AbilitySystem->GetAvatarActor() : nullptr);
	}

	const TWeakObjectPtr WeakThis(this);
	FActorSelectionOptions Options;
	Options.Player = Player;
	Options.IsRequestValid = [WeakThis, Handle, Id]()
	{
		const auto* Combat = WeakThis.Get();
		return Combat && Combat->IsCurrentRequest(Id) && Combat->CanRequestSkill(Handle);
	};
	Options.IsValidTarget = [WeakThis, Handle, Id](AActor* Target)
	{
		const auto* Combat = WeakThis.Get();
		return Combat && Combat->IsCurrentRequest(Id) && Combat->CanRequestSkill(Handle)
			&& Combat->FindSkill(Handle)->IsValidSkillTarget(Combat, Target);
	};
	if (!Selector->BeginSelection(MoveTemp(Options), [WeakThis, Id](AActor* Target)
	{
		if (auto* Combat = WeakThis.Get())
		{
			Combat->ConfirmSkill(Id, Target);
		}
	}, [WeakThis, Id]
	{
		if (auto* Combat = WeakThis.Get(); Combat && Combat->PendingSkill.Id == Id)
		{
			Combat->PendingSkill = {};
		}
	}))
	{
		PendingSkill = {};
		return false;
	}
	PendingSkill.Selector = Selector;
	return true;
}

bool UCombatActionComponent::IsCurrentRequest(FGuid Id) const
{
	return Id.IsValid() && PendingSkill.Id == Id && Turn.IsValid() && PendingSkill.Turn == Turn
		&& PendingSkill.TurnNumber == Turn->GetTurnNumber() && IsTakingTurn();
}

bool UCombatActionComponent::ConfirmSkill(FGuid Id, AActor* Target)
{
	if (PendingSkill.Id != Id)
	{
		return false;
	}
	const bool bCurrent = IsCurrentRequest(Id);
	const FGameplayAbilitySpecHandle Handle = PendingSkill.Handle;
	PendingSkill = {};
	if (!bCurrent || !CanRequestSkill(Handle))
	{
		return false;
	}

	const auto* Skill = FindSkill(Handle);
	switch (Skill->GetTargetType())
	{
	case ESkillTargetType::None:
		return AbilitySystem->TryActivateAbility(Handle);
	case ESkillTargetType::Self:
		return IsValid(Target) && Target == AbilitySystem->GetAvatarActor() && ActivateOnTarget(Handle, Target);
	case ESkillTargetType::Actor:
		return Skill->IsValidSkillTarget(this, Target) && ActivateOnTarget(Handle, Target);
	default:
		return false;
	}
}

void UCombatActionComponent::CancelSkillRequest()
{
	const auto Selector = PendingSkill.Selector;
	PendingSkill = {};
	if (auto* Selection = Selector.Get())
	{
		Selection->Cancel();
	}
}

void UCombatActionComponent::OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type Reason)
{
	SetTurnComponent(nullptr);
}

void UCombatActionComponent::RefreshTurn()
{
	if (auto* Movement = GetOwner()->FindComponentByClass<UPawnPathMoveComponent>())
	{
		Movement->SetManualMovementLocked(IsDefeated() || (Turn.IsValid() && Turn->IsRunning()));
	}
	if (PendingSkill.Id.IsValid() && !IsCurrentRequest(PendingSkill.Id))
	{
		CancelSkillRequest();
	}
	if (!AbilitySystem || !AbilitySystem->IsOwnerActorAuthoritative() || !IsTakingTurn())
	{
		return;
	}

	const int32 TurnNumber = Turn->GetTurnNumber();
	if (RefreshedTurnNumber != TurnNumber)
	{
		RefreshedTurnNumber = TurnNumber;
		const float MaxActionPoints = AbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetMaxActionPointsAttribute());
		AbilitySystem->SetNumericAttributeBase(UCombatAttributeSet::GetActionPointsAttribute(), MaxActionPoints);
	}
}
