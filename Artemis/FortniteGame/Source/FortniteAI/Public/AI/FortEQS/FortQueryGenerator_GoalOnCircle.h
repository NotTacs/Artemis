#pragma once
#include "CoreMinimal.h"

class FortQueryGenerator_GoalOnCircle
{
public:
	static void AddItemDataForCircle(UFortQueryGenerator_GoalOnCircle* __this, uint8* ContextRawData, UEnvQueryItemType* ContextItemType, const TArray<FNavLocation>& Locations, FEnvQueryInstance& OutQueryInstance);
	static void LoadModule();
};