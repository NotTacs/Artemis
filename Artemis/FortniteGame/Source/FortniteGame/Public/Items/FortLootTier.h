#pragma once

#include "CoreMinimal.h"

class UFortLootTier
{
public:
	static bool ChooseQuotaedLootTierKeyFromValidRows(FName& OutLootTierKey, int32& OutLootTier, const TArray<TPair<FName, FFortLootTierData*>>& ValidLootTierRows, ELootQuotaLevel QuotaLevel, FReservedRandomValues* ReservedRandomValues);
	static bool ChooseUnquotaedLootTierKey(FName& OutLootTierKey, int32& OutLootTier, const FName& LootTierGroup, int32 WorldLevel, FReservedRandomValues* ReservedRandomValues, int32 ForcedLootTier, const FGameplayTagContainer& StaticGameplayTags);
	static int32 FindLootTierFromKey(const FName& LootTierKey);
	static void FindValidLootTierRows(TArray<TPair<FName, FFortLootTierData*>>& OutLootTierDatas, float& OutWeights, FName TierGroup, int32 WorldLevel, int32 LootTier, const FGameplayTagContainer& StaticGameplayTags, ELootQuotaLevel QuotaLevel);
	static bool GetNumLootPackageDropsPerCategory(const FFortLootTierData* LootTierData, int32 NumLootPackageDrops, TMap<int32, int32>& OutNumDropsPerCategory, FReservedRandomValues* ReservedRandomValues);
	static bool PickLootTierKeyFromValidRows(FName& OutLootTierKey, int32& OutLootTier, float TotalWeight, const TArray<TPair<FName, FFortLootTierData*>>& ValidLootTierRows, FReservedRandomValues* ReservedRandomValues);
	static bool WillLootTierDropLoot(const FName& LootTierKey, const FString& ContextString, FReservedRandomValues* ReservedRandomValues);
};