#pragma once

#include "AITypes.h"
#include "Components/ActorComponent.h"
#include "EncounterPositionComponent.generated.h"

class UPawnPathMoveComponent;
struct FPathFollowingResult;

UCLASS()
class UEncounterPositionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UEncounterPositionComponent();
	static UEncounterPositionComponent* GetOrAdd(AActor& Actor);
	static bool PlaceParticipants(const TArray<AActor*>& Order);
	void SetStation(const FTransform& InStation);
	const FTransform& GetStation() const { return Station; }
	bool MoveTo(const FVector& Destination, float Tolerance, TFunction<void(bool)> OnFinished);
	void ReturnToStation(TFunction<void(bool)> OnFinished);
	void CancelMove();
	void FaceDirection(const FVector& Direction, float DeltaTime);
	float GetGroundSpeed() const { return GroundSpeed; }
	bool IsMoving() const { return static_cast<bool>(Completion) || static_cast<bool>(StationReady); }
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	void OnPawnMoveFinished(FAIRequestID Request, const FPathFollowingResult& Result);
	void CompleteMove(bool bArrived);
	void SettleAtStation(TFunction<void(bool)> OnFinished);

	FTransform Station = FTransform::Identity;
	TWeakObjectPtr<UPawnPathMoveComponent> PawnMovement;
	FDelegateHandle PawnMoveBinding;
	FAIRequestID PawnRequest = FAIRequestID::InvalidRequest;
	TArray<FVector> PathPoints;
	int32 NextPoint = 0;
	float GroundSpeed = 0.f;
	TFunction<void(bool)> Completion;
	TFunction<void(bool)> StationReady;
	double SettleDeadline = 0.;
};
