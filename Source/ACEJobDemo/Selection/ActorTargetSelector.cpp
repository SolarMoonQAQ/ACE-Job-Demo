#include "ActorTargetSelector.h"

#include "Engine/World.h"
#include "GameFramework/PlayerController.h"

bool UActorTargetSelector::BeginSelection(FActorSelectionOptions Options, TFunction<void(AActor*)> OnConfirmed,
	TFunction<void()> OnCancelled)
{
	if (IsSelecting() || !Options.Player.IsValid() || !Options.IsValidTarget || !OnConfirmed)
	{
		return false;
	}

	Config = MoveTemp(Options);
	ConfirmCallback = MoveTemp(OnConfirmed);
	CancelCallback = MoveTemp(OnCancelled);
	return true;
}

AActor* UActorTargetSelector::UpdatePreview()
{
	if (!IsSelecting())
	{
		return nullptr;
	}
	const APlayerController* Player = Config.Player.Get();
	if (!Player || (Config.IsRequestValid && !Config.IsRequestValid()))
	{
		Cancel();
		return nullptr;
	}
	FVector2D Position;
	return Player->GetMousePosition(Position.X, Position.Y) ? PreviewAtScreenPosition(Position) : nullptr;
}

AActor* UActorTargetSelector::PreviewAtScreenPosition(FVector2D Position) const
{
	const APlayerController* Player = Config.Player.Get();
	FVector Start;
	FVector Direction;
	if (Player && Player->DeprojectScreenPositionToWorld(Position.X, Position.Y, Start, Direction))
	{
		return PreviewAlongRay(Start, Start + Direction * Player->HitResultTraceDistance);
	}
	return nullptr;
}

AActor* UActorTargetSelector::PreviewAlongRay(const FVector& Start, const FVector& End) const
{
	const APlayerController* Player = Config.Player.Get();
	FHitResult Hit;
	if (IsSelecting() && Player && Player->GetWorld()->LineTraceSingleByChannel(
		Hit, Start, End, Config.TraceChannel, FCollisionQueryParams(SCENE_QUERY_STAT(SkillTargetSelection), false)))
	{
		AActor* Target = Hit.GetActor();
		if (IsValid(Target) && Config.IsValidTarget(Target))
		{
			return Target;
		}
	}
	return nullptr;
}

void UActorTargetSelector::ConfirmUnderCursor()
{
	Confirm(UpdatePreview());
}

bool UActorTargetSelector::Confirm(AActor* Target)
{
	if (!IsSelecting() || !IsValid(Target) || !Config.IsValidTarget(Target))
	{
		return false;
	}
	auto Callback = MoveTemp(ConfirmCallback);
	Reset();
	Callback(Target);
	return true;
}

void UActorTargetSelector::Cancel()
{
	auto Callback = MoveTemp(CancelCallback);
	Reset();
	if (Callback)
	{
		Callback();
	}
}

void UActorTargetSelector::Reset()
{
	Config = {};
	ConfirmCallback = nullptr;
	CancelCallback = nullptr;
}
