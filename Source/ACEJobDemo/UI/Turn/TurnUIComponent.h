#pragma once

#include "Components/ActorComponent.h"
#include "TurnUIComponent.generated.h"

class AController;
class APawn;
class APlayerController;
class UTurnComponent;
class UTurnHUDWidget;

UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class UTurnUIComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	void SetTurnComponent(UTurnComponent* Turn);

	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;

private:
	UFUNCTION()
	void OnControllerChanged(APawn* Pawn, AController* OldController, AController* NewController);

	void UpdateWidget(APlayerController* Player);
	void RemoveWidget();

	UPROPERTY(EditDefaultsOnly, Category = "Turn UI")
	TSubclassOf<UTurnHUDWidget> TurnHUDClass;

	UPROPERTY(Transient)
	TObjectPtr<UTurnHUDWidget> Widget;

	TWeakObjectPtr<UTurnComponent> CurrentTurn;
};
