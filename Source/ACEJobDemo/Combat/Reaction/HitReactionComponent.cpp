#include "HitReactionComponent.h"

#include "../CombatAttributeSet.h"
#include "AbilitySystemComponent.h"
#include "Animation/AnimInstance.h"
#include "Animation/AnimSequence.h"
#include "Components/SkeletalMeshComponent.h"
#include "Engine/SkeletalMesh.h"
#include "GameplayEffectExtension.h"
#include "UObject/ConstructorHelpers.h"

UHitReactionComponent::UHitReactionComponent()
{
	static const ConstructorHelpers::FObjectFinder<UAnimSequence> Death(
		TEXT("/Game/Demo/Combat/Animation/HitReaction/AS_CombatDeath.AS_CombatDeath"));
	DeathAnimation = Death.Object;
}

void UHitReactionComponent::BeginPlay()
{
	Super::BeginPlay();
	AbilitySystem = GetOwner()->FindComponentByClass<UAbilitySystemComponent>();
	if (UAbilitySystemComponent* System = AbilitySystem.Get())
	{
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute())
			.AddUObject(this, &UHitReactionComponent::OnHealthChanged);
	}
}

void UHitReactionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (UAbilitySystemComponent* System = AbilitySystem.Get())
	{
		System->GetGameplayAttributeValueChangeDelegate(UCombatAttributeSet::GetHealthAttribute()).RemoveAll(this);
	}
	Super::EndPlay(EndPlayReason);
}

void UHitReactionComponent::OnHealthChanged(const FOnAttributeChangeData& Change) const
{
	if (Change.NewValue <= 0.f || Change.NewValue >= Change.OldValue || !Change.GEModData)
	{
		return;
	}

	const FGameplayEffectContextHandle& Context = Change.GEModData->EffectSpec.GetContext();
	const FHitResult* Hit = Context.GetHitResult();
	const auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	UAnimInstance* Animation = Mesh ? Mesh->GetAnimInstance() : nullptr;
	if (!Hit || !Animation || !Mesh->GetSkeletalMeshAsset())
	{
		return;
	}

	const AActor* Instigator = Context.GetEffectCauser();
	const FVector TowardSource = IsValid(Instigator)
		? Instigator->GetActorLocation() - GetOwner()->GetActorLocation()
		: FVector(Hit->ImpactNormal);
	UAnimSequence* Sequence = ChooseAnimation(TowardSource.GetSafeNormal2D());
	if (Sequence && Sequence->GetSkeleton() == Mesh->GetSkeletalMeshAsset()->GetSkeleton())
	{
		Animation->PlaySlotAnimationAsDynamicMontage(Sequence, TEXT("DefaultSlot"), 0.06f, 0.12f, GetPlayRate(*Hit, *Mesh));
	}
}

float UHitReactionComponent::PlayDeathAnimation()
{
	auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	if (!Mesh)
	{
		return 0.f;
	}

	const EAnimationMode::Type PreviousMode = Mesh->GetAnimationMode();
	const float Duration = PlayOneShot(*Mesh, DeathAnimation);
	if (Duration > 0.f && !AnimationModeBeforeDeath.IsSet())
	{
		AnimationModeBeforeDeath = PreviousMode;
	}
	return Duration;
}

float UHitReactionComponent::PlayRecoveryAnimation(UAnimSequence* Sequence) const
{
	auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>();
	return Mesh && AnimationModeBeforeDeath.IsSet() ? PlayOneShot(*Mesh, Sequence) : 0.f;
}

void UHitReactionComponent::RestoreAnimationMode()
{
	if (AnimationModeBeforeDeath.IsSet())
	{
		if (auto* Mesh = GetOwner()->FindComponentByClass<USkeletalMeshComponent>())
		{
			if (AnimationModeBeforeDeath.GetValue() == EAnimationMode::AnimationSingleNode)
			{
				Mesh->InitAnim(true);
			}
			else
			{
				Mesh->SetAnimationMode(AnimationModeBeforeDeath.GetValue());
			}
		}
		AnimationModeBeforeDeath.Reset();
	}
}

float UHitReactionComponent::PlayOneShot(USkeletalMeshComponent& Mesh, UAnimSequence* Sequence) const
{
	const USkeletalMesh* MeshAsset = Mesh.GetSkeletalMeshAsset();
	if (!Sequence || !MeshAsset || Sequence->GetSkeleton() != MeshAsset->GetSkeleton())
	{
		return 0.f;
	}

	Mesh.PlayAnimation(Sequence, false);
	return Sequence->GetPlayLength() /
		FMath::Max(UE_SMALL_NUMBER, Sequence->RateScale * Mesh.GlobalAnimRateScale * GetOwner()->CustomTimeDilation);
}

UAnimSequence* UHitReactionComponent::ChooseAnimation(const FVector& SourceDirection) const
{
	const double Forward = FVector::DotProduct(GetOwner()->GetActorForwardVector(), SourceDirection);
	const double Side = FVector::DotProduct(GetOwner()->GetActorRightVector(), SourceDirection);
	if (FMath::Abs(Forward) >= FMath::Abs(Side))
	{
		return Forward >= 0. ? Front.Get() : Back.Get();
	}
	return Side >= 0. ? Right.Get() : Left.Get();
}

float UHitReactionComponent::GetPlayRate(const FHitResult& Hit, const USkeletalMeshComponent& Mesh) const
{
	const FString Bone = Hit.BoneName.ToString();
	if (Bone.StartsWith(TEXT("head")) || Bone.StartsWith(TEXT("neck")))
	{
		return 1.15f;
	}
	if (Bone.StartsWith(TEXT("thigh")) || Bone.StartsWith(TEXT("calf")) || Bone.StartsWith(TEXT("foot")))
	{
		return 0.85f;
	}
	if (Hit.BoneName.IsNone())
	{
		const double Height = Hit.ImpactPoint.Z;
		if (Mesh.DoesSocketExist(TEXT("neck_01")) && Height >= Mesh.GetSocketLocation(TEXT("neck_01")).Z)
		{
			return 1.15f;
		}
		if (Mesh.DoesSocketExist(TEXT("pelvis")) && Height < Mesh.GetSocketLocation(TEXT("pelvis")).Z)
		{
			return 0.85f;
		}
	}
	return 1.f;
}
