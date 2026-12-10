#pragma once

#include "Kismet/BlueprintFunctionLibrary.h"
#include "EncounterLibrary.generated.h"

class AActor;
class UTurnComponent;

UCLASS()
class ACEJOBDEMO_API UEncounterLibrary : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	UFUNCTION(BlueprintCallable, Category = "Encounter")
	static bool StartEncounter(UTurnComponent* Turn, const TArray<AActor*>& Order);
};
