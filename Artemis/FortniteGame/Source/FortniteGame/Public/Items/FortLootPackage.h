#pragma once

#include "CoreMinimal.h"

class UFortLootPackage
{
public:
	static bool PickLootDrops(TArray<FFortItemEntry>& OutLootToDrop, int32 WorldLevel, FName LootTierKey, IAbilitySystemInterface* AbilitySystemInterface, FReservedRandomValues* ReservedRandomValues, const FGameplayTagContainer& StaticGameplayTags, bool bAllowReRoll, bool bUseLootPreviewPackage);
	static void PickLootDropsFromLootPackage(TArray<FFortItemEntry>& OutLootToDrop, FName LootPackageName, int32 WorldLevel, int32 LootPackageCategory, IAbilitySystemInterface* AbilitySystemInterface, FReservedRandomValues* ReservedRandomValues, const FGameplayTagContainer& StaticGameplayTags, bool bAllowBonusDrops);
};