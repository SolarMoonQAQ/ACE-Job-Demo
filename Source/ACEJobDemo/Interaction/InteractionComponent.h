#pragma once

#include "Components/ActorComponent.h"
#include "Engine/EngineTypes.h"
#include "InteractionSettings.h"
#include "InteractionComponent.generated.h"

class UInteractableComponent;
class UTurnComponent;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FInteractionTargetChanged, UInteractableComponent*, Target);

UCLASS(ClassGroup = (Gameplay), meta = (BlueprintSpawnableComponent))
class ACEJOBDEMO_API UInteractionComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	UInteractionComponent();
	void SetTurnComponent(UTurnComponent* InTurn);
	void SetInteractionBlocked(bool bBlocked);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	FInteractionSettings Settings;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Interaction")
	TArray<TEnumAsByte<EObjectTypeQuery>> TargetObjectTypes;

	UPROPERTY(BlueprintAssignable, Category = "Interaction")
	FInteractionTargetChanged OnInteractionTargetChanged;

	UFUNCTION(BlueprintCallable, Category = "Interaction")
	void SetInteractionEnabled(bool bEnabled);

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Interaction")
	UInteractableComponent* FindBestTarget() const;

	UFUNCTION(BlueprintPure, Category = "Interaction")
	UInteractableComponent* GetCurrentTarget() const;

	UFUNCTION(BlueprintCallable, BlueprintPure = false, Category = "Interaction")
	bool TryInteract() const;
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type EndPlayReason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* ThisTickFunction) override;

private:
	bool IsInteractionAvailable() const;
	void RefreshInteractionTick();
	void RefreshCurrentTarget();
	void SetCurrentTarget(UInteractableComponent* Target);

	TWeakObjectPtr<UInteractableComponent> CurrentTarget;
	TWeakObjectPtr<UTurnComponent> Turn;
	bool bInteractionEnabled = true;
	bool bInteractionBlocked = false;
};
