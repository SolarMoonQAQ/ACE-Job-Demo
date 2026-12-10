#include "EncounterPositionComponent.h"

#include "../Movement/PawnPathMoveComponent.h"
#include "ChaosMover/Backends/ChaosMoverBackend.h"
#include "ChaosMover/ChaosMoverSimulation.h"
#include "DefaultMovementSet/InstantMovementEffects/BasicInstantMovementEffects.h"
#include "Engine/World.h"
#include "GameFramework/Actor.h"
#include "MoverComponent.h"
#include "NavigationPath.h"
#include "NavigationSystem.h"

namespace
{
	constexpr float StationSeparation = 300.f;
	constexpr float ArrivalTolerance = 14.f;
	constexpr float PathTurnRate = 720.f;

	void SyncMoverPlacement(AActor& Actor)
	{
		if (auto* Mover = Actor.FindComponentByClass<UMoverComponent>())
		{
			auto Effect = MakeShared<FAsyncTeleportEffect>();
			Effect->TargetLocation = Actor.GetActorLocation();
			Effect->TargetRotation = Actor.GetActorRotation();
			Effect->bUseActorRotation = false;
			if (auto* Backend = Actor.FindComponentByClass<UChaosMoverBackendComponent>(); Backend && !Backend->IsFixedDt())
			{
				if (auto* Simulation = Backend->GetSimulation())
				{
					const int32 Frame = Backend->GetCurrentSimFrame();
					if (Frame != INDEX_NONE)
					{
						Simulation->QueueInstantMovementEffect({
							FMoverSchedulingInfo(FMoverTime(Frame, 0.), FMoverTime(Frame + 1, 0.), true), Effect});
					}
				}
				return;
			}
			Mover->QueueInstantMovementEffect(Effect);
		}
	}
}

UEncounterPositionComponent::UEncounterPositionComponent()
{
	PrimaryComponentTick.bCanEverTick = true;
	PrimaryComponentTick.bStartWithTickEnabled = false;
}

UEncounterPositionComponent* UEncounterPositionComponent::GetOrAdd(AActor& Actor)
{
	if (auto* Existing = Actor.FindComponentByClass<UEncounterPositionComponent>())
	{
		return Existing;
	}

	auto* Position = NewObject<UEncounterPositionComponent>(&Actor);
	Actor.AddInstanceComponent(Position);
	Position->SetStation(Actor.GetActorTransform());
	Position->RegisterComponent();
	return Position;
}

void UEncounterPositionComponent::SetStation(const FTransform& InStation)
{
	Station = InStation;
}

bool UEncounterPositionComponent::PlaceParticipants(const TArray<AActor*>& Order)
{
	if (Order.IsEmpty() || Order.ContainsByPredicate([](const AActor* Actor) { return !IsValid(Actor); }))
	{
		return false;
	}

	if (Order.Num() == 2 && Order[0] != Order[1])
	{
		AActor& First = *Order[0];
		AActor& Second = *Order[1];
		const FTransform FirstBefore = First.GetActorTransform();
		const FTransform SecondBefore = Second.GetActorTransform();
		FVector Direction = (SecondBefore.GetLocation() - FirstBefore.GetLocation()).GetSafeNormal2D();
		if (Direction.IsNearlyZero())
		{
			Direction = First.GetActorForwardVector().GetSafeNormal2D();
		}
		const FVector Center = (FirstBefore.GetLocation() + SecondBefore.GetLocation()) * 0.5;
		FVector FirstPoint = Center - Direction * (StationSeparation * 0.5);
		FVector SecondPoint = Center + Direction * (StationSeparation * 0.5);
		FirstPoint.Z = FirstBefore.GetLocation().Z;
		SecondPoint.Z = SecondBefore.GetLocation().Z;

		const auto* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(First.GetWorld());
		const FVector Extent(60., 60., 180.);
		FNavLocation FirstNav;
		FNavLocation SecondNav;
		if (!Navigation || !Navigation->ProjectPointToNavigation(FirstPoint, FirstNav, Extent)
			|| !Navigation->ProjectPointToNavigation(SecondPoint, SecondNav, Extent))
		{
			return false;
		}
		FirstPoint.X = FirstNav.Location.X;
		FirstPoint.Y = FirstNav.Location.Y;
		SecondPoint.X = SecondNav.Location.X;
		SecondPoint.Y = SecondNav.Location.Y;
		Direction = (SecondPoint - FirstPoint).GetSafeNormal2D();
		if (FVector::DistSquared2D(FirstPoint, SecondPoint) < FMath::Square(StationSeparation * .7f)
			|| !First.TeleportTo(FirstPoint, Direction.Rotation())
			|| !Second.TeleportTo(SecondPoint, (-Direction).Rotation()))
		{
			First.SetActorTransform(FirstBefore, false, nullptr, ETeleportType::TeleportPhysics);
			Second.SetActorTransform(SecondBefore, false, nullptr, ETeleportType::TeleportPhysics);
			return false;
		}
		SyncMoverPlacement(First);
		SyncMoverPlacement(Second);
	}

	for (AActor* Actor : Order)
	{
		GetOrAdd(*Actor)->SetStation(Actor->GetActorTransform());
	}
	return true;
}

void UEncounterPositionComponent::ReturnToStation(TFunction<void(bool)> OnFinished)
{
	CancelMove();
	auto Arrive = [this, OnFinished = MoveTemp(OnFinished)](bool) mutable
	{
		if (GetOwner()->FindComponentByClass<UPawnPathMoveComponent>()
			&& GetOwner()->GetVelocity().SizeSquared2D() > FMath::Square(15.))
		{
			StationReady = MoveTemp(OnFinished);
			SettleDeadline = GetWorld()->GetTimeSeconds() + .5;
			SetComponentTickEnabled(true);
		}
		else
		{
			SettleAtStation(MoveTemp(OnFinished));
		}
	};
	if (FVector::DistSquared2D(GetOwner()->GetActorLocation(), Station.GetLocation()) <= FMath::Square(ArrivalTolerance)
		|| !MoveTo(Station.GetLocation(), ArrivalTolerance, Arrive))
	{
		Arrive(true);
	}
}

void UEncounterPositionComponent::SettleAtStation(TFunction<void(bool)> OnFinished)
{
	SetComponentTickEnabled(false);
	const bool bSettled = GetOwner()->TeleportTo(Station.GetLocation(), Station.GetRotation().Rotator());
	if (bSettled)
	{
		SyncMoverPlacement(*GetOwner());
	}
	OnFinished(bSettled);
}

bool UEncounterPositionComponent::MoveTo(const FVector& Destination, const float Tolerance, TFunction<void(bool)> OnFinished)
{
	if (IsMoving() || !OnFinished)
	{
		return false;
	}

	if (auto* Movement = GetOwner()->FindComponentByClass<UPawnPathMoveComponent>())
	{
		const FNavPathSharedPtr Path = Movement->FindPathTo(Destination, Tolerance);
		PawnRequest = Movement->FollowPath(Path, Tolerance);
		if (!PawnRequest.IsValid())
		{
			return false;
		}
		PawnMovement = Movement;
		PawnMoveBinding = Movement->OnRequestFinished.AddUObject(this, &UEncounterPositionComponent::OnPawnMoveFinished);
	}
	else
	{
		const auto* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
		const FVector Start = GetOwner()->GetActorLocation();
		FNavLocation StartOnNav;
		FNavLocation EndOnNav;
		const FVector StartExtent(120., 120., 180.);
		const double DestinationTolerance = Tolerance * 3.;
		const FVector EndExtent(DestinationTolerance, DestinationTolerance, 180.);
		if (Navigation && Navigation->ProjectPointToNavigation(Start, StartOnNav, StartExtent)
			&& Navigation->ProjectPointToNavigation(Destination, EndOnNav, EndExtent))
		{
			const UNavigationPath* Path = UNavigationSystemV1::FindPathToLocationSynchronously(
				this, StartOnNav.Location, EndOnNav.Location);
			if (Path && Path->IsValid() && !Path->IsPartial() && Path->PathPoints.Num() >= 2
				&& FVector::DistSquared2D(Path->PathPoints.Last(), Destination) <= FMath::Square(DestinationTolerance))
			{
				PathPoints = Path->PathPoints;
				const double HeightOffset = Start.Z - PathPoints[0].Z;
				for (FVector& Point : PathPoints)
				{
					Point.Z += HeightOffset;
				}
			}
		}
		if (PathPoints.IsEmpty())
		{
			// A static combat actor can take a short direct step on a clear lane near the edge of the navmesh.
			const FVector End(Destination.X, Destination.Y, Start.Z);
			const FCollisionQueryParams Query(SCENE_QUERY_STAT(EncounterShortStep), false, GetOwner());
			FCollisionObjectQueryParams Objects(ECC_WorldStatic);
			Objects.AddObjectTypesToQuery(ECC_WorldDynamic);
			if (FVector::DistSquared2D(Start, End) > FMath::Square(400.) || FMath::Abs(Destination.Z - Start.Z) > 80.
				|| GetWorld()->SweepTestByObjectType(Start, End, FQuat::Identity, Objects, FCollisionShape::MakeSphere(20.f), Query))
			{
				return false;
			}
			PathPoints = {Start, End};
		}
		NextPoint = 1;
		SetComponentTickEnabled(true);
	}
	Completion = MoveTemp(OnFinished);
	return true;
}

void UEncounterPositionComponent::TickComponent(const float DeltaTime, const ELevelTick TickType,
	FActorComponentTickFunction* TickFunction)
{
	Super::TickComponent(DeltaTime, TickType, TickFunction);

	AActor* Owner = GetOwner();
	if (StationReady)
	{
		if (Owner->GetVelocity().SizeSquared2D() <= FMath::Square(15.) || GetWorld()->GetTimeSeconds() >= SettleDeadline)
		{
			SettleAtStation(MoveTemp(StationReady));
		}
		return;
	}
	const FVector Destination = PathPoints[NextPoint];
	const FVector Start = Owner->GetActorLocation();
	const FVector Next = FMath::VInterpConstantTo(Start, Destination, DeltaTime, 520.f);
	FaceDirection(Destination - Start, DeltaTime);
	FHitResult Hit;
	const bool bMoved = Owner->SetActorLocation(Next, true, &Hit);
	GroundSpeed = DeltaTime > UE_SMALL_NUMBER ? FVector::Dist2D(Owner->GetActorLocation(), Start) / DeltaTime : 0.f;
	if (!bMoved || Hit.bBlockingHit)
	{
		CompleteMove(false);
	}
	else if (Next.Equals(Destination, 1.f) && ++NextPoint == PathPoints.Num())
	{
		CompleteMove(true);
	}
}

void UEncounterPositionComponent::FaceDirection(const FVector& Direction, const float DeltaTime)
{
	if (Direction.SizeSquared2D() > UE_SMALL_NUMBER)
	{
		AActor* Owner = GetOwner();
		FRotator Rotation = Owner->GetActorRotation();
		Rotation.Yaw = FMath::FixedTurn(Rotation.Yaw, Direction.Rotation().Yaw, PathTurnRate * DeltaTime);
		Owner->SetActorRotation(Rotation);
	}
}

void UEncounterPositionComponent::OnPawnMoveFinished(const FAIRequestID Request, const FPathFollowingResult& Result)
{
	if (Request == PawnRequest)
	{
		CompleteMove(Result.IsSuccess());
	}
}

void UEncounterPositionComponent::CompleteMove(bool bArrived)
{
	TFunction<void(bool)> OnFinished = MoveTemp(Completion);
	PawnRequest = FAIRequestID::InvalidRequest;
	CancelMove();
	if (OnFinished)
	{
		OnFinished(bArrived);
	}
}

void UEncounterPositionComponent::CancelMove()
{
	Completion = nullptr;
	StationReady = nullptr;
	SetComponentTickEnabled(false);
	PathPoints.Reset();
	GroundSpeed = 0.f;
	if (UPawnPathMoveComponent* Movement = PawnMovement.Get())
	{
		Movement->OnRequestFinished.Remove(PawnMoveBinding);
		if (PawnRequest.IsValid())
		{
			Movement->AbortMove(*this, FPathFollowingResultFlags::ForcedScript, PawnRequest);
		}
	}
	PawnRequest = FAIRequestID::InvalidRequest;
	PawnMoveBinding.Reset();
	PawnMovement.Reset();
}

void UEncounterPositionComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	CancelMove();
	Super::EndPlay(EndPlayReason);
}
