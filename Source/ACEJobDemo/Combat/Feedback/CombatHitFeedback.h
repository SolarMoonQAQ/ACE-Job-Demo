#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "Templates/SubclassOf.h"
#include "CombatHitFeedback.generated.h"

class AActor;
class APlayerController;
class UCameraShakeBase;
class UParticleSystem;
class USoundBase;
struct FHitResult;

UCLASS()
class ACEJOBDEMO_API UCombatHitFeedback : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Combat|Feedback")
	static void PlayHitCameraShake(AActor* Attacker, AActor* Victim);

	static void PlayParryImpact(const AActor& Defender, const AActor& Attacker, const FHitResult* Hit,
		UParticleSystem* Sparks, USoundBase* Clang);

private:
	static void PlayCameraShakeForActor(const AActor* Actor, TSubclassOf<UCameraShakeBase> ShakeClass, float Scale);
	static APlayerController* FindPlayerController(const AActor* Actor);
};
