#include "CombatParryComponent.h"

#include "../../Turn/TurnComponent.h"
#include "../CombatActionComponent.h"
#include "../CombatAttributeSet.h"
#include "../Feedback/CombatHitFeedback.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/InputComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"

UE_DEFINE_GAMEPLAY_TAG(TAG_Combat_Damage_Parryable, "Combat.Damage.Parryable");

void UCombatParryComponent::BeginPlay()
{
	Super::BeginPlay();

	Combat = GetOwner()->FindComponentByClass<UCombatActionComponent>();
	AbilitySystem = GetOwner()->FindComponentByClass<UAbilitySystemComponent>();
	if (auto* System = AbilitySystem.Get(); System && GetOwner()->HasAuthority())
	{
		auto& Queries = System->GameplayEffectApplicationQueries;
		Queries.Add(FGameplayEffectApplicationQuery::CreateUObject(this, &UCombatParryComponent::AllowIncomingEffect));
		ApplicationQuery = Queries.Last().GetHandle();
	}

	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UCombatParryComponent::OnControllerChanged);
		SetInputController(Cast<APlayerController>(Pawn->GetController()));
	}
}

void UCombatParryComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UCombatParryComponent::OnControllerChanged);
	}
	SetInputController(nullptr);
	if (ParryInput)
	{
		ParryInput->DestroyComponent();
		ParryInput = nullptr;
	}
	if (auto* System = AbilitySystem.Get(); System && ApplicationQuery.IsValid())
	{
		System->GameplayEffectApplicationQueries.RemoveAll([this](const FGameplayEffectApplicationQuery& Query)
		{
			return Query.GetHandle() == ApplicationQuery;
		});
	}
	Super::EndPlay(EndPlayReason);
}

void UCombatParryComponent::OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	SetInputController(Cast<APlayerController>(NewController));
}

void UCombatParryComponent::SetInputController(APlayerController* Player)
{
	if (APlayerController* Previous = InputController.Get())
	{
		Previous->PopInputComponent(ParryInput);
	}
	InputController.Reset();

	if (Player && Player->GetLocalPlayer())
	{
		if (!ParryInput)
		{
			ParryInput = NewObject<UInputComponent>(GetOwner(), NAME_None, RF_Transient);
			ParryInput->RegisterComponent();
			ParryInput->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &UCombatParryComponent::OnParryPressed)
				.bConsumeInput = false;
		}
		Player->PushInputComponent(ParryInput);
		InputController = Player;
	}
}

void UCombatParryComponent::OnParryPressed()
{
	TryParry();
}

bool UCombatParryComponent::TryParry()
{
	const auto* Actions = Combat.Get();
	UTurnComponent* Turn = Actions ? Actions->GetTurnComponent() : nullptr;
	AActor* Attacker = Turn ? Turn->GetActiveParticipant() : nullptr;
	if (!GetOwner()->HasAuthority() || !Attacker || Attacker == GetOwner()
		|| !Turn->GetParticipants().Contains(GetOwner()) || !AbilitySystem.IsValid()
		|| AbilitySystem->GetNumericAttribute(UCombatAttributeSet::GetHealthAttribute()) <= 0.f)
	{
		return false;
	}

	const double Now = GetWorld()->GetTimeSeconds();
	const int32 TurnNumber = Turn->GetTurnNumber();
	if (ArmedTurn.Get() == Turn && ArmedTurnNumber == TurnNumber && Now < ParryExpiresAt)
	{
		return false;
	}

	ArmedTurn = Turn;
	ArmedAgainst = Attacker;
	ArmedTurnNumber = TurnNumber;
	ParryExpiresAt = Now + ParryWindow;
	PlayParryAnimation();
	return true;
}

bool UCombatParryComponent::AllowIncomingEffect(const FActiveGameplayEffectsContainer& Effects, const FGameplayEffectSpec& Spec)
{
	const UTurnComponent* Turn = ArmedTurn.Get();
	const AActor* Attacker = ArmedAgainst.Get();
	if (!Turn || !Attacker || Turn->GetTurnNumber() != ArmedTurnNumber || Turn->GetActiveParticipant() != Attacker
		|| GetWorld()->GetTimeSeconds() >= ParryExpiresAt || Spec.GetContext().GetInstigator() != Attacker)
	{
		return true;
	}

	FGameplayTagContainer Tags;
	Spec.GetAllAssetTags(Tags);
	if (!Tags.HasTagExact(TAG_Combat_Damage_Parryable))
	{
		return true;
	}

	ParryExpiresAt = 0.;
	UCombatHitFeedback::PlayParryImpact(*GetOwner(), *Attacker, Spec.GetContext().GetHitResult(), ParrySparks, ParryClang);
	return false;
}

void UCombatParryComponent::PlayParryAnimation()
{
	const auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	const USkeletalMesh* MeshAsset = Mesh ? Mesh->GetSkeletalMeshAsset() : nullptr;
	UAnimInstance* Animation = MeshAsset ? Mesh->GetAnimInstance() : nullptr;
	if (Animation && ParryAnimation && MeshAsset->GetSkeleton() == ParryAnimation->GetSkeleton())
	{
		const float PlayRate = ParryAnimation->GetPlayLength() / ParryWindow;
		Animation->PlaySlotAnimationAsDynamicMontage(ParryAnimation, TEXT("DefaultSlot"), 0.035f, 0.08f, PlayRate);
	}
}
