#pragma once

#include "Blueprint/UserWidget.h"
#include "GameplayAbilitySpecHandle.h"
#include "TurnHUDWidget.generated.h"

class UActorTargetSelector;
class UAbilitySystemComponent;
class UPanelWidget;
class UProgressBar;
class USkillSlotWidget;
class UCombatActionComponent;
class UEndTurnWidget;
class UTextBlock;
class UTurnComponent;
struct FAbilityEndedData;
struct FOnAttributeChangeData;

UCLASS(Abstract)
class ACEJOBDEMO_API UTurnHUDWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetTurnComponent(UTurnComponent* InTurn);

protected:
	virtual void NativeOnInitialized() override;
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;
	virtual void NativeTick(const FGeometry& Geometry, float DeltaTime) override;
	virtual FReply NativeOnPreviewMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& Geometry, const FPointerEvent& Event) override;
	virtual FReply NativeOnPreviewKeyDown(const FGeometry& Geometry, const FKeyEvent& Event) override;

	UFUNCTION(BlueprintImplementableEvent, Category = "Turn UI")
	void OnTurnChanged(UTurnComponent* ActiveTurn);

private:
	void RemoveTurnBindings();
	void BindCombatActions(UCombatActionComponent* InActions);
	void RefreshCombatControls();
	void RefreshSkillBar();
	void UpdateEncounterCursor(bool bShow);
	void OnCombatAttributeChanged(const FOnAttributeChangeData& Change);
	void OnCombatAbilityEnded(const FAbilityEndedData& Ended);

	UFUNCTION()
	void RefreshTurnHUD();

	UFUNCTION()
	void OnTurnOwnerEndPlay(AActor* Actor, EEndPlayReason::Type EndPlayReason);

	UFUNCTION()
	void OnSkillClicked(FGameplayAbilitySpecHandle Handle);

	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UEndTurnWidget> EndTurnButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UPanelWidget> SkillBar;

	UPROPERTY(EditDefaultsOnly, Category = "Skill Bar")
	TSubclassOf<USkillSlotWidget> SkillSlotClass;

	UPROPERTY(Transient)
	TMap<FGameplayAbilitySpecHandle, TObjectPtr<USkillSlotWidget>> SkillSlots;

	UPROPERTY(Transient)
	TObjectPtr<UActorTargetSelector> Selector;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> HealthText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> HealthBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ActionPointsText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UProgressBar> ActionPointsBar;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TurnStatusText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> TargetHintText;

	TWeakObjectPtr<UTurnComponent> Turn;
	TWeakObjectPtr<UCombatActionComponent> CombatActions;
	TWeakObjectPtr<UAbilitySystemComponent> AbilitySystem;
	TWeakObjectPtr<AActor> PreviewTarget;
	bool bWasSelecting = false;
	bool bWasTurnEndBlocked = false;
	bool bShowingEncounterCursor = false;
};
