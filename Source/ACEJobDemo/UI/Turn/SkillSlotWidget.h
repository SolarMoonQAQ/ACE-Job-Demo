#pragma once

#include "Blueprint/UserWidget.h"
#include "GameplayAbilitySpecHandle.h"
#include "InputCoreTypes.h"
#include "SkillSlotWidget.generated.h"

class UButton;
class UImage;
class UTextBlock;
class UCombatSkillAbility;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FSkillClicked, FGameplayAbilitySpecHandle, Handle);

UCLASS(Abstract)
class ACEJOBDEMO_API USkillSlotWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	void SetSkill(const FGameplayAbilitySpecHandle Handle, const UCombatSkillAbility& Skill, const int32 Level);
	void SetAvailable(const bool bAvailable);
	FKey GetShortcut() const { return Shortcut; }

	UPROPERTY(BlueprintAssignable, Category = "Skill")
	FSkillClicked OnSkillClicked;

	UFUNCTION(BlueprintCallable, Category = "Skill")
	void RequestClick() const;

protected:
	virtual void NativeConstruct() override;
	virtual void NativeDestruct() override;

private:
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> SkillButton;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UImage> Icon;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> SkillNameText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> CostText;

	UPROPERTY(meta = (BindWidgetOptional))
	TObjectPtr<UTextBlock> ShortcutText;

	FGameplayAbilitySpecHandle SkillHandle;
	int32 SkillLevel = INDEX_NONE;
	FKey Shortcut;
	bool bIsAvailable = false;
};
