#pragma once

#include "Components/ActorComponent.h"
#include "EncounterCameraComponent.generated.h"

class AController;
class ALevelSequenceActor;
class APawn;
class APlayerController;
class UCameraComponent;
class ULevelSequence;
class ULevelSequencePlayer;
class UTurnComponent;

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class UEncounterCameraComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetTurnComponent(UTurnComponent* Turn);
	ULevelSequencePlayer* PlayAttackSequence(ULevelSequence* Sequence, const AActor& Target);
	void StopAttackSequence(const ULevelSequencePlayer* Playback);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(EEndPlayReason::Type EndPlayReason) override;

private:
	UPROPERTY(EditDefaultsOnly, Category = "Encounter Camera", meta = (ToolTip = "Name of the battle camera component to find or create on the owning pawn."))
	FName BattleCameraComponentName = TEXT("BattleCamera");

	UPROPERTY(EditDefaultsOnly, Category = "Encounter Camera", meta = (ToolTip = "Camera offset relative to the pawn's root when the encounter starts."))
	FTransform BattleCameraOffset = FTransform(FRotator(-19., -64., 0.), FVector(-140., 560., 290.));

	UPROPERTY(EditDefaultsOnly, Category = "Encounter Camera", meta = (ClampMin = "5", ClampMax = "170", Units = "deg"))
	float BattleCameraFieldOfView = 60.f;

	UFUNCTION()
	void OnTurnChanged();

	UFUNCTION()
	void OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	UFUNCTION()
	void EndAttackSequence();

	void ActivateBattleCamera(APlayerController* Player);
	UCameraComponent* CreateBattleCamera(AActor& Owner);
	void RestoreCamera();

	TWeakObjectPtr<UTurnComponent> CurrentTurn;
	TWeakObjectPtr<ALevelSequenceActor> AttackSequenceActor;
	TWeakObjectPtr<ULevelSequencePlayer> AttackSequencePlayer;
	TWeakObjectPtr<UCameraComponent> RuntimeBattleCamera;
	TWeakObjectPtr<UCameraComponent> ActiveBattleCamera;
	TWeakObjectPtr<APlayerController> ActivePlayer;
	TWeakObjectPtr<AActor> PreviousViewTarget;
	TArray<TWeakObjectPtr<UCameraComponent>> PreviouslyActiveCameras;
	FTransform SavedRelativeCameraTransform = FTransform::Identity;
	bool bSavedAbsoluteLocation = false;
	bool bSavedAbsoluteRotation = false;
	bool bSavedUsePawnControlRotation = false;
};
