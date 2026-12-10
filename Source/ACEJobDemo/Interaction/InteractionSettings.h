#pragma once

#include "CoreMinimal.h"
#include "InteractionSettings.generated.h"

USTRUCT(BlueprintType)
struct FInteractionSettings
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Detection", meta = (ClampMin = "0.0", Units = "cm"))
	float SearchRadius = 250.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Detection", meta = (ClampMin = "0.0", ClampMax = "180.0"))
	float MaxFacingAngle = 90.f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scoring", meta = (ClampMin = "0.0"))
	float DistanceWeight = 0.35f;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Scoring", meta = (ClampMin = "0.0"))
	float FacingWeight = 0.65f;
};
