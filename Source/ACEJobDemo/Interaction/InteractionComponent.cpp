#include "InteractionComponent.h"

#include "../Turn/TurnComponent.h"
#include "GameFramework/Actor.h"
#include "InteractableComponent.h"
#include "Kismet/KismetSystemLibrary.h"

namespace
{
	struct FInteractionReach
	{
		FInteractionReach(const AActor& Owner, const FInteractionSettings& Settings)
			: Origin(Owner.GetActorLocation())
			, Forward(Owner.GetActorForwardVector().GetSafeNormal2D())
			, RadiusSquared(FMath::Square(static_cast<double>(Settings.SearchRadius)))
			, HalfAngle(FMath::DegreesToRadians(FMath::Clamp<double>(Settings.MaxFacingAngle, 0.0, 180.0)))
			, MinDot(FMath::Cos(HalfAngle))
		{
		}

		bool Measure(const UInteractableComponent& Target, double& DistanceSquared, double& Dot) const
		{
			const FVector Offset = Target.GetComponentLocation() - Origin;
			DistanceSquared = Offset.SizeSquared();
			if (DistanceSquared > RadiusSquared)
			{
				return false;
			}
			const FVector Direction = Offset.GetSafeNormal2D();
			Dot = Direction.IsZero() ? 1.0 : FMath::Clamp(Forward.Dot(Direction), -1.0, 1.0);
			return Dot + UE_DOUBLE_SMALL_NUMBER >= MinDot;
		}

		FVector Origin;
		FVector Forward;
		double RadiusSquared;
		double HalfAngle;
		double MinDot;
	};
}

UInteractionComponent::UInteractionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.TickGroup = TG_PostPhysics;

	TargetObjectTypes = {
		UEngineTypes::ConvertToObjectType(ECC_WorldStatic),
		UEngineTypes::ConvertToObjectType(ECC_WorldDynamic),
		UEngineTypes::ConvertToObjectType(ECC_Pawn)
	};
}

void UInteractionComponent::SetTurnComponent(UTurnComponent* InTurn)
{
	Turn = InTurn;
	if (HasBegunPlay())
	{
		RefreshCurrentTarget();
	}
}

void UInteractionComponent::SetInteractionBlocked(const bool bBlocked)
{
	if (bInteractionBlocked != bBlocked)
	{
		bInteractionBlocked = bBlocked;
		RefreshInteractionTick();
	}
}

void UInteractionComponent::SetInteractionEnabled(const bool bEnabled)
{
	if (bInteractionEnabled != bEnabled)
	{
		bInteractionEnabled = bEnabled;
		RefreshInteractionTick();
	}
}

bool UInteractionComponent::IsInteractionAvailable() const
{
	const UTurnComponent* CurrentTurn = Turn.Get();
	return bInteractionEnabled && !bInteractionBlocked && (!CurrentTurn || !CurrentTurn->IsRunning());
}

void UInteractionComponent::RefreshInteractionTick()
{
	if (HasBegunPlay())
	{
		SetComponentTickEnabled(bInteractionEnabled && !bInteractionBlocked);
		RefreshCurrentTarget();
	}
}

void UInteractionComponent::BeginPlay()
{
	Super::BeginPlay();
	if (!bInteractionEnabled || bInteractionBlocked)
	{
		SetComponentTickEnabled(false);
	}
	RefreshCurrentTarget();
}

void UInteractionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	SetCurrentTarget(nullptr);
	Super::EndPlay(EndPlayReason);
}

void UInteractionComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* ThisTickFunction)
{
	Super::TickComponent(DeltaTime, TickType, ThisTickFunction);
	RefreshCurrentTarget();
}

UInteractableComponent* UInteractionComponent::FindBestTarget() const
{
	AActor* Owner = GetOwner();
	const double Radius = Settings.SearchRadius;
	if (!IsInteractionAvailable() || !IsValid(Owner) || !GetWorld() || Radius <= 0.0 || TargetObjectTypes.IsEmpty())
	{
		return nullptr;
	}

	const FInteractionReach Reach(*Owner, Settings);
	const double DistanceWeight = FMath::Max(0.f, Settings.DistanceWeight);
	const double FacingWeight = FMath::Max(0.f, Settings.FacingWeight);

	TArray<AActor*> Candidates;
	UKismetSystemLibrary::SphereOverlapActors(this, Reach.Origin, Settings.SearchRadius,
		TargetObjectTypes, nullptr, {Owner}, Candidates);

	UInteractableComponent* BestTarget = nullptr;
	double BestCost = TNumericLimits<double>::Max();
	double BestDistance = TNumericLimits<double>::Max();
	for (const AActor* Candidate : Candidates)
	{
		if (!IsValid(Candidate))
		{
			continue;
		}

		TInlineComponentArray<UInteractableComponent*> Targets(Candidate);
		for (UInteractableComponent* Target : Targets)
		{
			double DistanceSquared;
			double Dot;
			if (!IsValid(Target) || !Target->CanInteract(Owner) || !Reach.Measure(*Target, DistanceSquared, Dot))
			{
				continue;
			}

			const double Distance = FMath::Sqrt(DistanceSquared);
			const double AngleFraction = Reach.HalfAngle > 0.0 ? FMath::Min(FMath::Acos(Dot) / Reach.HalfAngle, 1.0) : 0.0;
			const double Cost = DistanceWeight * (Distance / Radius) + FacingWeight * AngleFraction;
			if (Cost < BestCost || (Cost == BestCost && Distance < BestDistance))
			{
				BestTarget = Target;
				BestCost = Cost;
				BestDistance = Distance;
			}
		}
	}
	return BestTarget;
}

UInteractableComponent* UInteractionComponent::GetCurrentTarget() const
{
	return CurrentTarget.Get();
}

bool UInteractionComponent::TryInteract() const
{
	AActor* Owner = GetOwner();
	UInteractableComponent* Target = GetCurrentTarget();
	if (!IsInteractionAvailable() || !IsValid(Owner) || !Target || Settings.SearchRadius <= 0.f || TargetObjectTypes.IsEmpty())
	{
		return false;
	}

	double DistanceSquared;
	double Dot;
	const FInteractionReach Reach(*Owner, Settings);
	return Reach.Measure(*Target, DistanceSquared, Dot) && Target->AcceptInteraction(Owner);
}

void UInteractionComponent::RefreshCurrentTarget()
{
	SetCurrentTarget(FindBestTarget());
}

void UInteractionComponent::SetCurrentTarget(UInteractableComponent* Target)
{
	const TWeakObjectPtr NextTarget(Target);
	if (!CurrentTarget.HasSameIndexAndSerialNumber(NextTarget))
	{
		CurrentTarget = NextTarget;
		OnInteractionTargetChanged.Broadcast(Target);
	}
}
