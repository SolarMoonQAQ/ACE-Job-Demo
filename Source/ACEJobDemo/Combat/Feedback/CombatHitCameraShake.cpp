#include "CombatHitCameraShake.h"

void UCombatHitShakePattern::GetShakePatternInfoImpl(FCameraShakeInfo& OutInfo) const
{
	OutInfo.Duration = FCameraShakeDuration(FMath::Max(Duration, UE_SMALL_NUMBER));
	OutInfo.BlendIn = BlendInTime;
	OutInfo.BlendOut = BlendOutTime;
}

void UCombatHitShakePattern::StartShakePatternImpl(const FCameraShakePatternStartParams& Params)
{
	State.Start(this, Params);
	ElapsedTime = 0.f;
	Phase = FVector(FMath::FRandRange(0.f, 2.f * PI), FMath::FRandRange(0.f, 2.f * PI),
		FMath::FRandRange(0.f, 2.f * PI));
}

void UCombatHitShakePattern::UpdateShakePatternImpl(const FCameraShakePatternUpdateParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	ElapsedTime += Params.DeltaTime;
	Evaluate(ElapsedTime, OutResult);
	OutResult.ApplyScale(State.Update(Params.DeltaTime));
}

void UCombatHitShakePattern::ScrubShakePatternImpl(const FCameraShakePatternScrubParams& Params,
	FCameraShakePatternUpdateResult& OutResult)
{
	ElapsedTime = Params.AbsoluteTime;
	Evaluate(ElapsedTime, OutResult);
	OutResult.ApplyScale(State.Scrub(Params.AbsoluteTime));
}

bool UCombatHitShakePattern::IsFinishedImpl() const
{
	return !State.IsPlaying();
}

void UCombatHitShakePattern::StopShakePatternImpl(const FCameraShakePatternStopParams& Params)
{
	State.Stop(Params.bImmediately);
}

void UCombatHitShakePattern::TeardownShakePatternImpl()
{
	State = FCameraShakeState();
	ElapsedTime = 0.f;
}

void UCombatHitShakePattern::Evaluate(const float InElapsedTime, FCameraShakePatternUpdateResult& OutResult) const
{
	const float Length = FMath::Max(Duration, UE_SMALL_NUMBER);
	const float Alpha = FMath::Clamp(InElapsedTime / Length, 0.f, 1.f);
	const float Envelope = FMath::Square(1.f - Alpha);
	const float Angle = InElapsedTime * Frequency * 2.f * PI;

	OutResult.Rotation.Pitch = FMath::Sin(Angle + Phase.X) * RotationAmplitude * Envelope;
	OutResult.Rotation.Yaw = FMath::Sin(Angle + Phase.Y) * RotationAmplitude * 0.8f * Envelope;
	OutResult.Rotation.Roll = FMath::Sin(Angle + Phase.Z) * RotationAmplitude * 0.4f * Envelope;
	OutResult.Location.X = FMath::Sin(Angle + Phase.Y) * LocationAmplitude * Envelope;
	OutResult.Location.Y = FMath::Sin(Angle + Phase.Z) * LocationAmplitude * 0.7f * Envelope;
	OutResult.Location.Z = FMath::Sin(Angle + Phase.X) * LocationAmplitude * 0.6f * Envelope;
}

UCombatHitCameraShake::UCombatHitCameraShake(const FObjectInitializer& ObjectInitializer)
	: Super(ObjectInitializer.SetDefaultSubobjectClass<UCombatHitShakePattern>(TEXT("RootShakePattern")))
{
	bSingleInstance = true;
}
