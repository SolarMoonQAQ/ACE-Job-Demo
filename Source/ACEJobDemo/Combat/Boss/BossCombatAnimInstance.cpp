#include "BossCombatAnimInstance.h"

#include "../../Encounter/EncounterPositionComponent.h"
#include "GameFramework/Actor.h"

void UBossCombatAnimInstance::NativeUpdateAnimation(float DeltaSeconds)
{
	Super::NativeUpdateAnimation(DeltaSeconds);

	const AActor* Owner = GetOwningActor();
	const auto* Position = Owner ? Owner->FindComponentByClass<UEncounterPositionComponent>() : nullptr;
	GroundSpeed = Position ? Position->GetGroundSpeed() : 0.f;
	bIsMoving = GroundSpeed > 3.f;
}
