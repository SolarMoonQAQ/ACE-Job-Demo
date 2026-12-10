#pragma once

#include "Abilities/GameplayAbility.h"
#include "InputCoreTypes.h"
#include "CombatSkillAbility.generated.h"

class UCombatActionComponent;
class UTexture2D;

UENUM(BlueprintType)
enum class ESkillTargetType : uint8
{
	None,
	Self,
	Actor
};

UCLASS(Abstract, Blueprintable)
class ACEJOBDEMO_API UCombatSkillAbility : public UGameplayAbility
{
	GENERATED_BODY()

public:
	constexpr ESkillTargetType GetTargetType() const { return TargetType; }
	const FText& GetSkillName() const { return SkillName; }
	UTexture2D* GetSkillIcon() const { return SkillIcon; }
	FKey GetShortcut() const { return Shortcut; }

	UFUNCTION(BlueprintNativeEvent, Category = "Skill")
	bool IsValidSkillTarget(const UCombatActionComponent* Combat, const AActor* Target) const;

protected:
	UPROPERTY(EditDefaultsOnly, Category = "Skill")
	ESkillTargetType TargetType = ESkillTargetType::None;

	UPROPERTY(EditDefaultsOnly, Category = "Skill|Presentation")
	FText SkillName;

	UPROPERTY(EditDefaultsOnly, Category = "Skill|Presentation")
	TObjectPtr<UTexture2D> SkillIcon;

	UPROPERTY(EditDefaultsOnly, Category = "Skill|Presentation")
	FKey Shortcut;
};
