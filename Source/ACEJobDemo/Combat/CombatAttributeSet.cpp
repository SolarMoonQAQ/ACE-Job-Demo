#include "CombatAttributeSet.h"

void UCombatAttributeSet::PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const
{
	Super::PreAttributeBaseChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UCombatAttributeSet::PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue)
{
	Super::PreAttributeChange(Attribute, NewValue);
	ClampAttribute(Attribute, NewValue);
}

void UCombatAttributeSet::PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue)
{
	Super::PostAttributeChange(Attribute, OldValue, NewValue);

	FGameplayAttribute Resource;
	if (Attribute == GetMaxHealthAttribute() && GetHealth() > NewValue)
	{
		Resource = GetHealthAttribute();
	}
	else if (Attribute == GetMaxActionPointsAttribute() && GetActionPoints() > NewValue)
	{
		Resource = GetActionPointsAttribute();
	}

	if (Resource.IsValid())
	{
		if (UAbilitySystemComponent* AbilitySystem = GetOwningAbilitySystemComponent())
		{
			AbilitySystem->SetNumericAttributeBase(Resource, NewValue);
		}
	}
}

void UCombatAttributeSet::ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const
{
	if (Attribute == GetHealthAttribute())
	{
		NewValue = FMath::Clamp(NewValue, 0.f, GetMaxHealth());
	}
	else if (Attribute == GetMaxHealthAttribute())
	{
		NewValue = FMath::Max(0.f, NewValue);
	}
	else if (Attribute == GetActionPointsAttribute())
	{
		NewValue = FMath::FloorToFloat(FMath::Clamp(NewValue, 0.f, GetMaxActionPoints()));
	}
	else if (Attribute == GetMaxActionPointsAttribute())
	{
		NewValue = FMath::FloorToFloat(FMath::Max(0.f, NewValue));
	}
}
