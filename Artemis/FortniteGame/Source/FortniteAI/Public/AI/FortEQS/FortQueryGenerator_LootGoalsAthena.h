#pragma once
#include "CoreMinimal.h"

class FortQueryGenerator_LootGoalsAthena
{
public:
	static bool HasAnyMatchingGameplayTagsOnLootElement(const UAthenaAIServiceLoot* AIServiceLoot, const FAILootOctreeElement& LootElement, const FGameplayTagContainer& GameplayTagContainer);
	static void GenerateItems(UFortQueryGenerator_LootGoalsAthena* __this, FEnvQueryInstance& QueryInstance);
	static void LoadModule();
};