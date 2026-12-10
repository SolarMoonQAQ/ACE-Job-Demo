#include "EncounterCameraComponent.h"

#include "../Turn/TurnComponent.h"
#include "Camera/CameraComponent.h"
#include "DefaultLevelSequenceInstanceData.h"
#include "Engine/World.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/PlayerController.h"
#include "LevelSequence.h"
#include "LevelSequenceActor.h"
#include "LevelSequencePlayer.h"
#include "TimerManager.h"

void UEncounterCameraComponent::BeginPlay()
{
	Super::BeginPlay();
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.AddUniqueDynamic(this, &UEncounterCameraComponent::OnControllerChanged);
	}
}

void UEncounterCameraComponent::EndPlay(const EEndPlayReason::Type EndPlayReason)
{
	if (APawn* Pawn = Cast<APawn>(GetOwner()))
	{
		Pawn->ReceiveControllerChangedDelegate.RemoveDynamic(this, &UEncounterCameraComponent::OnControllerChanged);
	}
	SetTurnComponent(nullptr);
	if (UCameraComponent* Camera = RuntimeBattleCamera.Get())
	{
		Camera->DestroyComponent();
	}
	Super::EndPlay(EndPlayReason);
}

void UEncounterCameraComponent::SetTurnComponent(UTurnComponent* Turn)
{
	if (Turn && CurrentTurn.Get() == Turn)
	{
		return;
	}
	if (UTurnComponent* Previous = CurrentTurn.Get())
	{
		Previous->OnTurnChanged.RemoveDynamic(this, &UEncounterCameraComponent::OnTurnChanged);
		if (AActor* TurnOwner = Previous->GetOwner())
		{
			TurnOwner->OnEndPlay.RemoveDynamic(this, &UEncounterCameraComponent::OnTurnOwnerEndPlay);
		}
	}
	CurrentTurn.Reset();
	RestoreCamera();

	const APawn* Pawn = Cast<APawn>(GetOwner());
	if (Pawn && IsValid(Turn) && Turn->IsRunning())
	{
		CurrentTurn = Turn;
		Turn->OnTurnChanged.AddUniqueDynamic(this, &UEncounterCameraComponent::OnTurnChanged);
		Turn->GetOwner()->OnEndPlay.AddUniqueDynamic(this, &UEncounterCameraComponent::OnTurnOwnerEndPlay);
		ActivateBattleCamera(Cast<APlayerController>(Pawn->GetController()));
	}
}

void UEncounterCameraComponent::OnTurnChanged()
{
	const UTurnComponent* Turn = CurrentTurn.Get();
	if (!Turn || !Turn->IsRunning())
	{
		SetTurnComponent(nullptr);
	}
}

void UEncounterCameraComponent::OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason)
{
	SetTurnComponent(nullptr);
}

void UEncounterCameraComponent::OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController)
{
	if (CurrentTurn.IsValid())
	{
		RestoreCamera();
		ActivateBattleCamera(Cast<APlayerController>(NewController));
	}
}

ULevelSequencePlayer* UEncounterCameraComponent::PlayAttackSequence(ULevelSequence* Sequence, const AActor& Target)
{
	if (!IsValid(Sequence) || !ActivePlayer.IsValid() || !ActiveBattleCamera.IsValid()
		|| AttackSequencePlayer.IsValid())
	{
		return nullptr;
	}

	FMovieSceneSequencePlaybackSettings Settings;
	Settings.FinishCompletionStateOverride = EMovieSceneCompletionModeOverride::ForceRestoreState;
	ALevelSequenceActor* SequenceActor = nullptr;
	ULevelSequencePlayer* Playback = ULevelSequencePlayer::CreateLevelSequencePlayer(this, Sequence, Settings, SequenceActor);
	if (!Playback || !SequenceActor)
	{
		if (SequenceActor)
		{
			SequenceActor->Destroy();
		}
		return nullptr;
	}

	const AActor* Attacker = GetOwner();
	const FVector AttackerLocation = Attacker->GetActorLocation();
	const FVector TargetLocation = Target.GetActorLocation();
	const FVector Direction = (TargetLocation - AttackerLocation).GetSafeNormal2D();
	const float Yaw = Direction.IsNearlyZero() ? Attacker->GetActorRotation().Yaw : Direction.Rotation().Yaw;
	SequenceActor->bOverrideInstanceData = true;
	CastChecked<UDefaultLevelSequenceInstanceData>(SequenceActor->DefaultInstanceData)->TransformOrigin =
		FTransform(FRotator(0., Yaw, 0.), (AttackerLocation + TargetLocation) * 0.5);

	AttackSequenceActor = SequenceActor;
	AttackSequencePlayer = Playback;
	Playback->OnFinished.AddUniqueDynamic(this, &UEncounterCameraComponent::EndAttackSequence);
	Playback->OnStop.AddUniqueDynamic(this, &UEncounterCameraComponent::EndAttackSequence);
	Playback->Play();
	return Playback;
}

void UEncounterCameraComponent::StopAttackSequence(const ULevelSequencePlayer* Playback)
{
	if (Playback && Playback == AttackSequencePlayer.Get())
	{
		EndAttackSequence();
	}
}

void UEncounterCameraComponent::EndAttackSequence()
{
	ALevelSequenceActor* SequenceActor = AttackSequenceActor.Get();
	ULevelSequencePlayer* Playback = AttackSequencePlayer.Get();
	if (!SequenceActor && !Playback)
	{
		return;
	}
	AttackSequenceActor.Reset();
	AttackSequencePlayer.Reset();

	if (Playback)
	{
		Playback->OnFinished.RemoveDynamic(this, &UEncounterCameraComponent::EndAttackSequence);
		Playback->OnStop.RemoveDynamic(this, &UEncounterCameraComponent::EndAttackSequence);
		if (Playback->IsPlaying() || Playback->IsPaused())
		{
			Playback->Stop();
		}
	}
	if (APlayerController* Player = ActivePlayer.Get(); Player && Player->GetPawn() == GetOwner())
	{
		// The battle camera stays active and retains the opening transform while Sequencer owns the view target.
		Player->SetViewTarget(GetOwner());
	}
	if (SequenceActor && !SequenceActor->IsActorBeingDestroyed())
	{
		// Sequencer still uses its tick manager after broadcasting OnStop.
		SequenceActor->GetWorld()->GetTimerManager().SetTimerForNextTick(FTimerDelegate::CreateWeakLambda(SequenceActor, [SequenceActor]
		{
			SequenceActor->Destroy();
		}));
	}
}

void UEncounterCameraComponent::ActivateBattleCamera(APlayerController* Player)
{
	if (!IsValid(Player) || !Player->GetLocalPlayer())
	{
		return;
	}

	AActor* Owner = GetOwner();
	const TInlineComponentArray<UCameraComponent*> Cameras(Owner);
	UCameraComponent* const* Match = Cameras.FindByPredicate([this](const UCameraComponent* Camera)
	{
		return IsValid(Camera) && Camera->GetFName() == BattleCameraComponentName;
	});
	UCameraComponent* BattleCamera = Match ? *Match : CreateBattleCamera(*Owner);
	if (!BattleCamera)
	{
		UE_LOG(LogTemp, Warning, TEXT("%s: encounter camera component '%s' could not be created."),
			*GetNameSafe(Owner), *BattleCameraComponentName.ToString());
		return;
	}

	ActiveBattleCamera = BattleCamera;
	ActivePlayer = Player;
	PreviousViewTarget = Player->GetViewTarget();
	for (UCameraComponent* Camera : Cameras)
	{
		if (IsValid(Camera) && Camera->IsActive())
		{
			PreviouslyActiveCameras.Add(Camera);
			Camera->Deactivate();
		}
	}

	// Evaluate the Blueprint offset at the player's starting position, then hold that world-space view.
	const FTransform OpeningView = BattleCamera->GetComponentTransform();
	SavedRelativeCameraTransform = BattleCamera->GetRelativeTransform();
	bSavedAbsoluteLocation = BattleCamera->IsUsingAbsoluteLocation();
	bSavedAbsoluteRotation = BattleCamera->IsUsingAbsoluteRotation();
	bSavedUsePawnControlRotation = BattleCamera->bUsePawnControlRotation;
	BattleCamera->bUsePawnControlRotation = false;
	BattleCamera->SetAbsolute(true, true, BattleCamera->IsUsingAbsoluteScale());
	BattleCamera->SetWorldLocationAndRotation(OpeningView.GetLocation(), OpeningView.GetRotation());
	BattleCamera->Activate();
	Player->SetViewTarget(Owner);
}

UCameraComponent* UEncounterCameraComponent::CreateBattleCamera(AActor& Owner)
{
	USceneComponent* Root = Owner.GetRootComponent();
	if (!Root || BattleCameraComponentName.IsNone() || FindObjectFast<UObject>(&Owner, BattleCameraComponentName))
	{
		return nullptr;
	}

	// An SCS camera attached to an inherited root can be mistaken for that root by Chaos Mover's asset validator.
	UCameraComponent* Camera = NewObject<UCameraComponent>(&Owner, BattleCameraComponentName, RF_Transient);
	Camera->SetupAttachment(Root);
	Camera->SetRelativeTransform(BattleCameraOffset);
	Camera->SetFieldOfView(BattleCameraFieldOfView);
	Camera->SetAutoActivate(false);
	Owner.AddInstanceComponent(Camera);
	Camera->RegisterComponent();
	RuntimeBattleCamera = Camera;
	return Camera;
}

void UEncounterCameraComponent::RestoreCamera()
{
	EndAttackSequence();
	if (UCameraComponent* BattleCamera = ActiveBattleCamera.Get())
	{
		BattleCamera->Deactivate();
		BattleCamera->bUsePawnControlRotation = bSavedUsePawnControlRotation;
		BattleCamera->SetAbsolute(bSavedAbsoluteLocation, bSavedAbsoluteRotation, BattleCamera->IsUsingAbsoluteScale());
		BattleCamera->SetRelativeTransform(SavedRelativeCameraTransform);
	}
	for (const TWeakObjectPtr<UCameraComponent>& Previous : PreviouslyActiveCameras)
	{
		if (UCameraComponent* Camera = Previous.Get())
		{
			Camera->Activate();
		}
	}
	APlayerController* Player = ActivePlayer.Get();
	AActor* ViewTarget = PreviousViewTarget.Get();
	if (Player && ViewTarget && Player->GetViewTarget() == GetOwner())
	{
		Player->SetViewTarget(ViewTarget);
	}
	PreviouslyActiveCameras.Reset();
	ActiveBattleCamera.Reset();
	ActivePlayer.Reset();
	PreviousViewTarget.Reset();
}
