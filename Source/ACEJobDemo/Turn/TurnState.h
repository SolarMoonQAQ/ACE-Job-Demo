#pragma once

#include "Containers/Array.h"
#include "UObject/ObjectPtr.h"
#include "TurnState.generated.h"

class AActor;

USTRUCT()
struct FTurnState
{
	GENERATED_BODY()

	int32 Round = 1;
	int32 TurnNumber = 0;
	int32 CurrentIndex = INDEX_NONE;

	UPROPERTY()
	TArray<TObjectPtr<AActor>> Order;
};
