#pragma once

#include "Blueprint/UserWidget.h"
#include "EndTurnWidget.generated.h"

class UTurnComponent;

UCLASS()
class ACEJOBDEMO_API UEndTurnWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void UpdateTurnVisibility(UTurnComponent* InTurn);

protected:
	virtual void NativeConstruct() override;

private:
	UFUNCTION()
	void OnEndTurnClicked();

	TWeakObjectPtr<UTurnComponent> Turn;
};
