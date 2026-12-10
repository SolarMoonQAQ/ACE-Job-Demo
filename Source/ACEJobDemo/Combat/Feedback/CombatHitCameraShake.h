#pragma once

#include "Camera/CameraShakeBase.h"
#include "CombatHitCameraShake.generated.h"

UCLASS()
class UCombatHitShakePattern : public UCameraShakePattern
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "0.01", Units = "s"))
	float Duration = 0.35f;

	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "0", Units = "s"))
	float BlendInTime = 0.02f;

	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "0", Units = "s"))
	float BlendOutTime = 0.12f;

	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "0"))
	float RotationAmplitude = 1.f;

	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "0"))
	float LocationAmplitude = 1.f;

	UPROPERTY(EditAnywhere, Category = "Hit Shake", meta = (ClampMin = "1"))
	float Frequency = 10.f;

private:
	virtual void GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const override;
	virtual void StartShakePatternImpl(const FCameraShakePatternStartParams& Params) override;
	virtual void UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params,
		FCameraShakePatternUpdateResult& OutResult) override;
	virtual void ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params,
		FCameraShakePatternUpdateResult& OutResult) override;
	virtual bool IsFinishedImpl() const override;
	virtual void StopShakePatternImpl(const FCameraShakePatternStopParams& Params) override;
	virtual void TeardownShakePatternImpl() override;

	void Evaluate(float InElapsedTime, FCameraShakePatternUpdateResult& OutResult) const;

	FCameraShakeState State;
	FVector Phase = FVector::ZeroVector;
	float ElapsedTime = 0.f;
};

UCLASS()
class UCombatHitCameraShake : public UCameraShakeBase
{
	GENERATED_BODY()

public:
	UCombatHitCameraShake(const FObjectInitializer& ObjectInitializer);
};
