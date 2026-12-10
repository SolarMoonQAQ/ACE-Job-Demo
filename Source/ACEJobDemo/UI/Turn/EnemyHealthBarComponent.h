#pragma once

#include "Components/WidgetComponent.h"
#include "EnemyHealthBarComponent.generated.h"

class UAbilitySystemComponent;
class USkeletalMeshComponent;
class UTurnComponent;
struct FOnAttributeChangeData;

UCLASS(ClassGroup = (UI), meta = (BlueprintSpawnableComponent))
class UEnemyHealthBarComponent : public UWidgetComponent
{
	GENERATED_BODY()

public:
	UEnemyHealthBarComponent();
	void SetTurnComponent(UTurnComponent* InTurn);

protected:
	virtual void BeginPlay() override;
	virtual void EndPlay(const EEndPlayReason::Type Reason) override;
	virtual void TickComponent(float DeltaTime, ELevelTick TickType, FActorComponentTickFunction* TickFunction) override;

private:
	UFUNCTION()
	void RefreshHealth();

	void OnHealthChanged(const FOnAttributeChangeData& Change);
	void UpdateAnchor();

	UPROPERTY(EditAnywhere, Category = "Enemy Health Bar")
	FName HeadSocket = TEXT("head");

	UPROPERTY(EditAnywhere, Category = "Enemy Health Bar", meta = (ClampMin = "0", Units = "cm"))
	float HeadClearance = 30.f;

	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<USkeletalMeshComponent> Mesh;
	TWeakObjectPtr<UTurnComponent> Turn;
};
