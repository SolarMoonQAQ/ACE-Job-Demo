#include "SkillSlotWidget.h"

#include "../../Combat/CombatAttributeSet.h"
#include "../../Combat/CombatSkillAbility.h"
#include "Components/Button.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "GameplayEffect.h"

void USkillSlotWidget::NativeConstruct()
{
	Super::NativeConstruct();
	if (SkillButton)
	{
		SkillButton->OnClicked.AddUniqueDynamic(this, &USkillSlotWidget::RequestClick);
	}
	SetAvailable(bIsAvailable);
}

void USkillSlotWidget::NativeDestruct()
{
	if (SkillButton)
	{
		SkillButton->OnClicked.RemoveDynamic(this, &USkillSlotWidget::RequestClick);
	}
	Super::NativeDestruct();
}

void USkillSlotWidget::SetSkill(const FGameplayAbilitySpecHandle Handle, const UCombatSkillAbility& Skill, const int32 Level)
{
	if (SkillHandle == Handle && SkillLevel == Level)
	{
		return;
	}
	SkillHandle = Handle;
	SkillLevel = Level;
	Shortcut = Skill.GetShortcut();

	if (Icon)
	{
		Icon->SetBrushFromTexture(Skill.GetSkillIcon());
		Icon->SetVisibility(Skill.GetSkillIcon() ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
	}
	if (SkillNameText)
	{
		SkillNameText->SetText(Skill.GetSkillName());
	}
	if (ShortcutText)
	{
		ShortcutText->SetText(Shortcut.IsValid() ? Shortcut.GetDisplayName(false) : FText::GetEmpty());
	}
	if (CostText)
	{
		float Cost = 0.f;
		bool bKnown = true;
		if (const UGameplayEffect* Effect = Skill.GetCostGameplayEffect())
		{
			for (const FGameplayModifierInfo& Modifier : Effect->Modifiers)
			{
				if (Modifier.Attribute != UCombatAttributeSet::GetActionPointsAttribute())
				{
					continue;
				}

				float Magnitude = 0.f;
				if (Modifier.ModifierOp != EGameplayModOp::Additive
					|| !Modifier.ModifierMagnitude.GetStaticMagnitudeIfPossible(Level, Magnitude))
				{
					bKnown = false;
					break;
				}
				Cost -= Magnitude;
			}
		}
		CostText->SetText(bKnown
			? FText::Format(NSLOCTEXT("SkillSlot", "ActionPointCost", "{0} AP"), FText::AsNumber(FMath::Max(0.f, Cost)))
			: NSLOCTEXT("SkillSlot", "VariableCost", "Variable AP"));
	}
}

void USkillSlotWidget::SetAvailable(const bool bAvailable)
{
	if (SkillButton && SkillButton->GetIsEnabled() != bAvailable)
	{
		SkillButton->SetIsEnabled(bAvailable);
	}
	bIsAvailable = bAvailable;
}

void USkillSlotWidget::RequestClick() const
{
	if (bIsAvailable && SkillHandle.IsValid())
	{
		OnSkillClicked.Broadcast(SkillHandle);
	}
}
