#pragma once

#include "Blueprint/UserWidget.h"
#include "EnemyHealthBarWidget.generated.h"

class UProgressBar;
class UTextBlock;

UCLASS(Abstract)
class UEnemyHealthBarWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateHealth(float Health, float MaxHealth);

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;
};
