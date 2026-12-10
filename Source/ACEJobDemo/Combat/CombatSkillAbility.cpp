#include "CombatSkillAbility.h"

#include "CombatActionComponent.h"
#include "GameFramework/Actor.h"

bool UCombatSkillAbility::IsValidSkillTarget_Implementation(const UCombatActionComponent* Combat,
	const AActor* Target) const
{
	return IsValid(Combat) && IsValid(Target) && Combat->GetWorld() == Target->GetWorld();
}
