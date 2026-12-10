#include "PawnPathMoveComponent.h"

#include "DefaultMovementSet/NavMoverComponent.h"
#include "GameFramework/Actor.h"
#include "NavigationSystem.h"

DEFINE_LOG_CATEGORY_STATIC(LogPawnPathMove, Log, All);

FNavPathSharedPtr UPawnPathMoveComponent::FindPathTo(const FVector& Destination, float MaxProjectionOffset) const
{
	UNavigationSystemV1* Navigation = FNavigationSystem::GetCurrent<UNavigationSystemV1>(GetWorld());
	const UNavMoverComponent* NavMover = GetOwner()->FindComponentByClass<UNavMoverComponent>();
	if (!Navigation || !NavMover)
	{
		UE_LOG(LogPawnPathMove, Verbose, TEXT("Missing navigation system or nav mover on %s"), *GetNameSafe(GetOwner()));
		return nullptr;
	}

	const FVector Start = NavMover->GetFeetLocation();
	const FNavAgentProperties& Agent = NavMover->GetNavAgentPropertiesRef();
	const ANavigationData* Data = Navigation->GetNavDataForProps(Agent, Start);
	FNavLocation StartPoint;
	FNavLocation Point;
	const FVector StartSearchExtent(120., 120., 160.);
	const FVector SearchExtent(MaxProjectionOffset, MaxProjectionOffset, 160.f);
	if (!Data || !Navigation->ProjectPointToNavigation(Start, StartPoint, StartSearchExtent, Data)
		|| !Navigation->ProjectPointToNavigation(Destination, Point, SearchExtent, Data)
		|| FVector::DistSquared2D(Destination, Point.Location) > FMath::Square(MaxProjectionOffset))
	{
		UE_LOG(LogPawnPathMove, Verbose, TEXT("Cannot project %s to navigation data %s"), *Destination.ToString(), *GetNameSafe(Data));
		return nullptr;
	}

	FPathFindingQuery Query(GetOwner(), *Data, StartPoint.Location, Point.Location);
	Query.SetAllowPartialPaths(false);
	const FPathFindingResult Result = Navigation->FindPathSync(Agent, Query);
	UE_LOG(LogPawnPathMove, Verbose, TEXT("Path %s to %s: result %d"), *StartPoint.Location.ToString(),
		*Point.Location.ToString(), static_cast<int32>(Result.Result));
	return Result.IsSuccessful() && Result.Path.IsValid() && !Result.Path->IsPartial() ? Result.Path : nullptr;
}

FAIRequestID UPawnPathMoveComponent::FollowPath(const FNavPathSharedPtr& NewPath, float GoalTolerance)
{
	if (!NewPath.IsValid() || GetStatus() != EPathFollowingStatus::Idle)
	{
		return FAIRequestID::InvalidRequest;
	}

	Initialize();
	FAIMoveRequest Request(NewPath->GetEndLocation());
	Request.SetAcceptanceRadius(GoalTolerance);
	Request.SetReachTestIncludesAgentRadius(false);
	Request.SetReachTestIncludesGoalRadius(false);
	Request.SetAllowPartialPath(false);
	Request.SetProjectGoalLocation(false);
	const FAIRequestID Id = RequestMove(Request, NewPath);
	UE_LOG(LogPawnPathMove, Verbose, TEXT("Path request %u, status %d"), Id.GetID(), static_cast<int32>(GetStatus()));
	return Id;
}

bool UPawnPathMoveComponent::ShouldStopMovementOnPathFinished() const
{
	// Let Mover brake when the path input ends. NavMover's forced stop queues an instant effect.
	return false;
}

void UPawnPathMoveComponent::SetFacing(const FVector& Direction)
{
	Facing = Direction.GetSafeNormal2D();
}

void UPawnPathMoveComponent::ClearFacing()
{
	Facing.Reset();
}

void UPawnPathMoveComponent::SetManualMovementLocked(bool bLocked)
{
	bManualMovementLocked = bLocked;
}

void UPawnPathMoveComponent::ProduceInput_Implementation(int32 SimTimeMs, FMoverInputCmdContext& InputCmd)
{
	if (!bManualMovementLocked && !Facing.IsSet())
	{
		return;
	}
	FCharacterDefaultInputs& Inputs = InputCmd.InputCollection.FindOrAddMutableDataByType<FCharacterDefaultInputs>();
	if (bManualMovementLocked)
	{
		const bool bFollowingPath = GetStatus() == EPathFollowingStatus::Moving
			&& Inputs.GetMoveInputType() == EMoveInputType::Velocity;
		if (!bFollowingPath)
		{
			Inputs.SetMoveInput(EMoveInputType::DirectionalIntent, FVector::ZeroVector);
			Inputs.OrientationIntent = FVector::ZeroVector;
		}
		Inputs.bIsJumpPressed = false;
		Inputs.bIsJumpJustPressed = false;
		Inputs.SuggestedMovementMode = NAME_None;
	}
	if (Facing.IsSet())
	{
		Inputs.SetMoveInput(EMoveInputType::DirectionalIntent, FVector::ZeroVector);
		Inputs.OrientationIntent = Facing.GetValue();
		Inputs.bUsingMovementBase = false;
		Inputs.MovementBase = nullptr;
		Inputs.MovementBaseBoneName = NAME_None;
		Inputs.bIsJumpPressed = false;
		Inputs.bIsJumpJustPressed = false;
	}
}
