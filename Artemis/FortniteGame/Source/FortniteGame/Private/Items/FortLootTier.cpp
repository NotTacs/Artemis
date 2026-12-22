#include "pch.h"
#include "../../Public/Items/FortLootTier.h"

bool UFortLootTier::ChooseQuotaedLootTierKeyFromValidRows(FName& OutLootTierKey, int32& OutLootTier, const TArray<TPair<FName, FFortLootTierData*>>& ValidLootTierRows, ELootQuotaLevel QuotaLevel, FReservedRandomValues* ReservedRandomValues)
{
	TArray<TPair<FName, FFortLootTierData*>> QuotaLootTierRows;
	float TotalWeight = 0.0f;

	for (const TPair<FName, FFortLootTierData*>& LootTierRow : ValidLootTierRows)
	{
		const FFortLootTierData* LootTierData = LootTierRow.Value();
		if (LootTierData && LootTierData->QuotaLevel == QuotaLevel)
		{
			QuotaLootTierRows.Add(LootTierRow);
			TotalWeight += LootTierData->Weight;
		}
	}

	return PickLootTierKeyFromValidRows(OutLootTierKey, OutLootTier, TotalWeight, QuotaLootTierRows, ReservedRandomValues);
}

bool UFortLootTier::ChooseUnquotaedLootTierKey(FName& OutLootTierKey, int32& OutLootTier, const FName& LootTierGroup, int32 WorldLevel, FReservedRandomValues* ReservedRandomValues, int32 ForcedLootTier, const FGameplayTagContainer& StaticGameplayTags)
{
	TArray<TPair<FName, FFortLootTierData*>> ValidLootTierRows;
	float TotalWeight = 0.0f;
	FindValidLootTierRows(ValidLootTierRows, TotalWeight, LootTierGroup, WorldLevel, INDEX_NONE, StaticGameplayTags, ELootQuotaLevel::Unlimited);

	float PickWeight = 0.0f;

	if (ForcedLootTier == INDEX_NONE)
	{
		PickWeight = TotalWeight;
	}
	else
	{
		TMap<int32, TPair<TArray<TPair<FName, FFortLootTierData*>>, float>> RowsByLootTier;

		for (const TPair<FName, FFortLootTierData*>& LootTierRow : ValidLootTierRows)
		{
			const FFortLootTierData* LootTierData = LootTierRow.Value();

			if (TPair<TArray<TPair<FName, FFortLootTierData*>>, float>* LootTierBucket = RowsByLootTier.Find(LootTierData->LootTier))
			{
				LootTierBucket->Key().Add(LootTierRow);
				LootTierBucket->Value() += LootTierData->Weight;
			}
			else
			{
				TPair<TArray<TPair<FName, FFortLootTierData*>>, float>& NewLootTierBucket = RowsByLootTier.Add(LootTierData->LootTier);
				NewLootTierBucket.Key().Add(LootTierRow);
				NewLootTierBucket.Value() = LootTierData->Weight;
			}
		}

		ValidLootTierRows.Empty();

		int32 LootTier = ForcedLootTier;

		do
		{
			const TPair<TArray<TPair<FName, FFortLootTierData*>>, float>* LootTierBucket = RowsByLootTier.Find(LootTier);
			if (LootTierBucket && LootTierBucket->Key().Num() > 0)
			{
				ValidLootTierRows.Append(LootTierBucket->Key());
				PickWeight = LootTierBucket->Value();
			}

			--LootTier;
		} while (LootTier >= 0 && ValidLootTierRows.Num() == 0);
	}

	return PickLootTierKeyFromValidRows(OutLootTierKey, OutLootTier, PickWeight, ValidLootTierRows, ReservedRandomValues);
}

int32 UFortLootTier::FindLootTierFromKey(const FName& LootTierKey)
{
	static const FString ContextString(TEXT("UFortLootTier::FindLootTierFromKey"));

	if (const FFortLootTierData* LootTierData = UFortGameData::Get()->FindLootTierDataRow(LootTierKey, ContextString))
	{
		return LootTierData->LootTier;
	}

	return INDEX_NONE;
}

void UFortLootTier::FindValidLootTierRows(TArray<TPair<FName, FFortLootTierData*>>& OutLootTierDatas, float& OutWeights, FName TierGroup, int32 WorldLevel, int32 LootTier, const FGameplayTagContainer& StaticGameplayTags, ELootQuotaLevel QuotaLevel)
{
	OutWeights = 0.0f;

	UFortGameData::Get()->FindLootTierDataByPredicate(OutLootTierDatas, OutWeights, [&](const FFortLootTierData* LootTierData)
		{
			if (TierGroup != LootTierData->TierGroup)
			{
				return false;
			}

			if (LootTier != INDEX_NONE && LootTier != LootTierData->LootTier)
			{
				return false;
			}

			if (QuotaLevel < ELootQuotaLevel::NumLevels && QuotaLevel != LootTierData->QuotaLevel)
			{
				return false;
			}

			if (!LootTierData->RequiredGameplayTags.IsEmpty() && !StaticGameplayTags.HasAll(LootTierData->RequiredGameplayTags))
			{
				return false;
			}

			if (WorldLevel >= 0)
			{
				if (LootTierData->MaxWorldLevel >= 0 && WorldLevel > LootTierData->MaxWorldLevel)
				{
					return false;
				}

				if (LootTierData->MinWorldLevel >= 0 && WorldLevel < LootTierData->MinWorldLevel)
				{
					return false;
				}
			}

			return true;
		});
}

bool UFortLootTier::GetNumLootPackageDropsPerCategory(const FFortLootTierData* LootTierData, int32 NumLootPackageDrops, TMap<int32, int32>& OutNumDropsPerCategory, FReservedRandomValues* ReservedRandomValues)
{
	OutNumDropsPerCategory.Empty();

	if (!LootTierData)
	{
		return false;
	}

	const int32 NumCategories = LootTierData->LootPackageCategoryMinArray.Num();
	if (NumCategories != LootTierData->LootPackageCategoryWeightArray.Num() || NumCategories != LootTierData->LootPackageCategoryMaxArray.Num())
	{
		return false;
	}

	int32 NumDropsAssigned = 0;

	for (int32 CategoryIndex = 0; CategoryIndex < LootTierData->LootPackageCategoryMinArray.Num(); ++CategoryIndex)
	{
		const int32 CategoryMin = LootTierData->LootPackageCategoryMinArray[CategoryIndex];
		if (CategoryMin > 0)
		{
			OutNumDropsPerCategory.Add(CategoryIndex, CategoryMin);
			NumDropsAssigned += CategoryMin;
		}
	}

	if (NumDropsAssigned > NumLootPackageDrops)
	{
		UE_LOG(LogFort, Warning, TEXT("%s"), *FString::Printf(TEXT("Requested %i loot drops but minimum drops is %i for loot package %s"), NumLootPackageDrops, NumDropsAssigned, *LootTierData->LootPackage.ToFString()));
	}

	TMap<int32, int32> CategoryWeights;
	int32 TotalWeight = 0;

	for (int32 CategoryIndex = 0; CategoryIndex < LootTierData->LootPackageCategoryWeightArray.Num(); ++CategoryIndex)
	{
		const int32 CategoryWeight = LootTierData->LootPackageCategoryWeightArray[CategoryIndex];
		if (CategoryWeight > 0)
		{
			const int32 CategoryMax = LootTierData->LootPackageCategoryMaxArray[CategoryIndex];
			if (CategoryMax < 0 || OutNumDropsPerCategory.FindRef(CategoryIndex) < CategoryMax)
			{
				TotalWeight += CategoryWeight;
				CategoryWeights.Add(CategoryIndex, CategoryWeight);
			}
		}
	}

	if (NumDropsAssigned >= NumLootPackageDrops)
	{
		return true;
	}

	while (TotalWeight > 0)
	{
		const float RandomValue = ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand();
		int32 PickWeight = FMath::RoundToInt(TotalWeight * RandomValue);

		TMap<int32, int32>::TIterator CategoryIt = CategoryWeights.CreateIterator();
		while (PickWeight > CategoryIt.Value())
		{
			PickWeight -= CategoryIt.Value();
			++CategoryIt;
		}

		const int32 CategoryIndex = CategoryIt.Key();
		const int32 CategoryMax = LootTierData->LootPackageCategoryMaxArray[CategoryIndex];

		int32& CategoryNumDrops = OutNumDropsPerCategory.FindOrAdd(CategoryIndex);
		++CategoryNumDrops;
		++NumDropsAssigned;

		if (CategoryMax >= 0)
		{
			if (CategoryNumDrops > CategoryMax)
			{
				UE_LOG(LogFort, Warning, TEXT("%s"), *FString::Printf(TEXT("We have dropped %i items of category %i but the max is %i for tier group %s at tier %i."), CategoryNumDrops, CategoryIndex, CategoryMax, *LootTierData->TierGroup.ToFString(), LootTierData->LootTier));
			}

			if (CategoryNumDrops >= CategoryMax)
			{
				TotalWeight -= CategoryIt.Value();
				CategoryIt.RemoveCurrent();
			}
		}

		if (NumDropsAssigned >= NumLootPackageDrops)
		{
			return true;
		}
	}

	UE_LOG(LogFort, Warning, TEXT("%s"), *FString::Printf(TEXT("Requested %i loot drops but maximum drops is %i for loot package %s"), NumLootPackageDrops, NumDropsAssigned, *LootTierData->LootPackage.ToFString()));
	return true;
}

bool UFortLootTier::PickLootTierKeyFromValidRows(FName& OutLootTierKey, int32& OutLootTier, float TotalWeight, const TArray<TPair<FName, FFortLootTierData*>>& ValidLootTierRows, FReservedRandomValues* ReservedRandomValues)
{
	if (FMath::IsNearlyZero(TotalWeight))
	{
		return false;
	}

	float PickWeight = (ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand()) * TotalWeight;

	for (const TPair<FName, FFortLootTierData*>& LootTierRow : ValidLootTierRows)
	{
		const FFortLootTierData* LootTierData = LootTierRow.Value();

		if (PickWeight <= LootTierData->Weight)
		{
			OutLootTier = LootTierData->LootTier;
			OutLootTierKey = LootTierRow.Key();
			return true;
		}

		PickWeight -= LootTierData->Weight;
	}

	return false;
}

bool UFortLootTier::WillLootTierDropLoot(const FName& LootTierKey, const FString& ContextString, FReservedRandomValues* ReservedRandomValues)
{
	if (LootTierKey.IsNone())
	{
		return false;
	}

	const FFortLootTierData* LootTierData = UFortGameData::Get()->FindLootTierDataRow(LootTierKey, ContextString);
	if (!LootTierData)
	{
		return false;
	}

	const float RandomValue = ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand();
	return LootTierData->NumLootPackageDrops > 0.0f && RandomValue <= LootTierData->NumLootPackageDrops;
}