#pragma once

#include "AbilitySystemComponent.h"
#include "AttributeSet.h"
#include "CombatAttributeSet.generated.h"

UCLASS()
class UCombatAttributeSet : public UAttributeSet
{
	GENERATED_BODY()

public:
	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, Health)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(Health)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, MaxHealth)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxHealth)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, ActionPoints)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(ActionPoints)

	GAMEPLAYATTRIBUTE_PROPERTY_GETTER(UCombatAttributeSet, MaxActionPoints)
	GAMEPLAYATTRIBUTE_VALUE_GETTER(MaxActionPoints)

	virtual void PreAttributeBaseChange(const FGameplayAttribute& Attribute, float& NewValue) const override;
	virtual void PreAttributeChange(const FGameplayAttribute& Attribute, float& NewValue) override;
	virtual void PostAttributeChange(const FGameplayAttribute& Attribute, const float OldValue, const float NewValue) override;

private:
	void ClampAttribute(const FGameplayAttribute& Attribute, float& NewValue) const;

	UPROPERTY(BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData Health;

	UPROPERTY(BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData MaxHealth{100.f};

	UPROPERTY(BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData ActionPoints;

	UPROPERTY(BlueprintReadOnly, Category = "Combat", meta = (AllowPrivateAccess = "true"))
	FGameplayAttributeData MaxActionPoints{2.f};
};
