#pragma once

#include "MoverSimulationTypes.h"
#include "Navigation/PathFollowingComponent.h"
#include "PawnPathMoveComponent.generated.h"

UCLASS(ClassGroup = (Movement), meta = (BlueprintSpawnableComponent))
class UPawnPathMoveComponent : public UPathFollowingComponent, public IMoverInputProducerInterface
{
	GENERATED_BODY()

public:
	FNavPathSharedPtr FindPathTo(const FVector& Destination, float MaxProjectionOffset) const;
	FAIRequestID FollowPath(const FNavPathSharedPtr& NewPath, float GoalTolerance);

	void SetFacing(const FVector& Direction);
	void ClearFacing();
	void SetManualMovementLocked(bool bLocked);
	virtual void ProduceInput_Implementation(int32 SimTimeMs, FMoverInputCmdContext& InputCmd) override;

protected:
	virtual bool ShouldStopMovementOnPathFinished() const override;

private:
	TOptional<FVector> Facing;
	bool bManualMovementLocked = false;
};
