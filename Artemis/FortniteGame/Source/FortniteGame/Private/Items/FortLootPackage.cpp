#include "pch.h"
#include "../../Public/Items/FortLootPackage.h"
#include "../../Public/Items/FortLootTier.h"

bool UFortLootPackage::PickLootDrops(TArray<FFortItemEntry>& OutLootToDrop, int32 WorldLevel, FName LootTierKey, IAbilitySystemInterface* AbilitySystemInterface, FReservedRandomValues* ReservedRandomValues, const FGameplayTagContainer& StaticGameplayTags, bool bAllowReRoll, bool bUseLootPreviewPackage)
{
	if (LootTierKey.IsNone())
	{
		return false;
	}

	UFortGameData* GameData = UFortGameData::Get();

	const FFortLootTierData* LootTierData = GameData->FindLootTierDataRow(LootTierKey, TEXT("UFortLootPackage::PickLootDrops"));
	if (!LootTierData || !GameData->HasLootPackageData())
	{
		return false;
	}

	const int32 NumLootToDropBefore = OutLootToDrop.Num();
	const FName LootPackageName = bUseLootPreviewPackage ? LootTierData->LootPreviewPackage : LootTierData->LootPackage;

	UE_LOG(LogFortLoot, Verbose, TEXT("Selecting %f drops from %s"), LootTierData->NumLootPackageDrops, *LootPackageName.ToFString());

	if (!LootPackageName.IsNone() && LootTierData->NumLootPackageDrops > 0.0f)
	{
		int32 NumLootPackageDrops = 1;

		if (!bUseLootPreviewPackage && LootTierData->NumLootPackageDrops >= 1.0f)
		{
			NumLootPackageDrops = FMath::FloorToInt(LootTierData->NumLootPackageDrops);

			const float ExtraDropChance = LootTierData->NumLootPackageDrops - NumLootPackageDrops;
			if (ExtraDropChance > KINDA_SMALL_NUMBER)
			{
				const float RandomValue = ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand();
				if (ExtraDropChance >= RandomValue)
				{
					++NumLootPackageDrops;
				}
			}
		}

		UE_LOG(LogFortLoot, Verbose, TEXT("Actual number of loot drops is: %i"), NumLootPackageDrops);

		TMap<int32, int32> NumDropsPerCategory;

		if (bUseLootPreviewPackage)
		{
			NumDropsPerCategory.Add(0, 1);
		}
		else
		{
			UFortLootTier::GetNumLootPackageDropsPerCategory(LootTierData, NumLootPackageDrops, NumDropsPerCategory, ReservedRandomValues);
		}

		for (const TPair<int32, int32>& CategoryDrops : NumDropsPerCategory)
		{
			UE_LOG(LogFortLoot, Verbose, TEXT("Dropping %i loot packages from drop category %i"), CategoryDrops.Value(), CategoryDrops.Key());

			for (int32 DropIndex = 0; DropIndex < CategoryDrops.Value(); ++DropIndex)
			{
				const bool bAllowBonusDrops = !bUseLootPreviewPackage && bAllowReRoll && LootTierData->bAllowBonusLootDrops;
				PickLootDropsFromLootPackage(OutLootToDrop, LootPackageName, WorldLevel, CategoryDrops.Key(), AbilitySystemInterface, ReservedRandomValues, StaticGameplayTags, bAllowBonusDrops);
			}
		}
	}

	const bool bDroppedLoot = OutLootToDrop.Num() > NumLootToDropBefore;

	for (int32 LootIndex = 0; LootIndex < OutLootToDrop.Num(); ++LootIndex)
	{
		FFortItemEntry& LootEntry = OutLootToDrop[LootIndex];
		if (!LootEntry.ItemDefinition || LootEntry.ItemDefinition->DoesAllowMultipleStacks())
		{
			continue;
		}

		for (int32 OtherIndex = LootIndex + 1; OtherIndex < OutLootToDrop.Num(); ++OtherIndex)
		{
			if (OutLootToDrop[OtherIndex].ItemDefinition == LootEntry.ItemDefinition)
			{
				LootEntry.SetCount(LootEntry.Count + OutLootToDrop[OtherIndex].Count);
				OutLootToDrop.RemoveAt(OtherIndex--, 1, true);
			}
		}
	}

	return bDroppedLoot;
}

void UFortLootPackage::PickLootDropsFromLootPackage(TArray<FFortItemEntry>& OutLootToDrop, FName LootPackageName, int32 WorldLevel, int32 LootPackageCategory, IAbilitySystemInterface* AbilitySystemInterface, FReservedRandomValues* ReservedRandomValues, const FGameplayTagContainer& StaticGameplayTags, bool bAllowBonusDrops)
{
	TArray<TPair<FName, FFortLootPackageData*>> LootPackageDatas;
	float TotalWeight = 0.0f;

	UFortGameData::Get()->FindLootPackageDataByPredicate(LootPackageDatas, TotalWeight, [&](const FFortLootPackageData* LootPackageData)
		{
			if (LootPackageName != LootPackageData->LootPackageID)
			{
				return false;
			}

			if (LootPackageCategory != INDEX_NONE && LootPackageData->LootPackageCategory != LootPackageCategory)
			{
				return false;
			}

			if (!LootPackageData->RequiredTag.IsNone())
			{
				const FGameplayTag RequiredTag = FGameplayTag::RequestGameplayTag(LootPackageData->RequiredTag, true);
				if (!RequiredTag.IsValid() || !StaticGameplayTags.HasTag(RequiredTag))
				{
					return false;
				}
			}

			if (WorldLevel >= 0)
			{
				if (LootPackageData->MaxWorldLevel >= 0 && WorldLevel > LootPackageData->MaxWorldLevel)
				{
					return false;
				}

				if (LootPackageData->MinWorldLevel >= 0 && WorldLevel < LootPackageData->MinWorldLevel)
				{
					return false;
				}
			}

			return true;
		});

	if (TotalWeight == 0.0f)
	{
		FString Message = FString::Printf(TEXT("Loot Package %s has no valid weights with the following data:\nLootPackageCategory: %d\nWorldLevel: %d\nTags: "), *LootPackageName.ToFString(), LootPackageCategory, WorldLevel);

		for (const FGameplayTag& GameplayTag : StaticGameplayTags)
		{
			Message += FString::Printf(TEXT("%s "), *GameplayTag.GetTagName().ToFString());
		}

		UE_LOG(LogFortLoot, Warning, TEXT("%s"), *Message);
	}

	float PickWeight = (ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand()) * TotalWeight;

	FFortLootPackageData* PickedLootPackageData = nullptr;

	for (const TPair<FName, FFortLootPackageData*>& LootPackageRow : LootPackageDatas)
	{
		if (PickWeight <= LootPackageRow.Value()->Weight)
		{
			PickedLootPackageData = LootPackageRow.Value();
			break;
		}

		PickWeight -= LootPackageRow.Value()->Weight;
	}

	if (PickedLootPackageData)
	{
		UE_LOG(LogFortLoot, Verbose, TEXT("PickLootDropsFromLootPackage selected package %s"), *PickedLootPackageData->LootPackageID.ToFString());

		if (!PickedLootPackageData->LootPackageCall.IsEmpty())
		{
			for (int32 CallIndex = 0; CallIndex < PickedLootPackageData->Count; ++CallIndex)
			{
				PickLootDropsFromLootPackage(OutLootToDrop, FName(*PickedLootPackageData->LootPackageCall, FNAME_Add), WorldLevel, INDEX_NONE, AbilitySystemInterface, ReservedRandomValues, StaticGameplayTags, false);
			}
		}
		else if (PickedLootPackageData->ItemDefinition.ObjectID.AssetPathName.IsNone())
		{
			UE_LOG(LogFortLoot, Warning, TEXT("%s"), *FString::Printf(TEXT("Loot Package %s does not contain a LootPackageCall or ItemDefinition."), *PickedLootPackageData->LootPackageID.ToFString()));
		}
		else if (UFortItemDefinition* ItemDefinition = FFortAssets::GetAsset<UFortItemDefinition>(PickedLootPackageData->ItemDefinition))
		{
			int32 CountMultiplier = 1;

			if (PickedLootPackageData->bAllowBonusDrops && AbilitySystemInterface)
			{
				/*if (UAbilitySystemComponent* AbilitySystemComponent = AbilitySystemInterface->GetAbilitySystemComponent())
				{
					static const FGameplayEffectAttributeCaptureDefinition DoubleLootCaptureDef(FGameplayAttribute(FindFieldChecked<UProperty>(UFortPlayerAttrSet::StaticClass(), TEXT("DoubleItemLootChance"))), EGameplayEffectAttributeCaptureSource::Source, true);

					FGameplayEffectAttributeCaptureSpec CaptureSpec(DoubleLootCaptureDef);
					AbilitySystemComponent->CaptureAttributeForGameplayEffect(CaptureSpec);

					if (CaptureSpec.HasValidCapture())
					{
						FGameplayTagContainer SourceTags;
						ItemDefinition->GetOwnedGameplayTags(SourceTags);
						SourceTags.AppendTags(StaticGameplayTags);
						AbilitySystemComponent->GetOwnedGameplayTags(SourceTags);

						FAggregatorEvaluateParameters EvaluateParameters;
						EvaluateParameters.SourceTags = &SourceTags;

						float DoubleItemLootChance = 0.0f;
						if (CaptureSpec.AttemptCalculateAttributeMagnitude(EvaluateParameters, DoubleItemLootChance))
						{
							const float RandomValue = ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand();
							if (DoubleItemLootChance > 0.0f)
							{
								CountMultiplier = DoubleItemLootChance >= RandomValue ? 2 : 1;
							}
						}
					}
				}*/
			}

			int32 ItemLevel = 0;
			if (UFortWorldItemDefinition* WorldItemDefinition = Cast<UFortWorldItemDefinition>(ItemDefinition))
			{
				//ItemLevel = UFortLootLevel::GetItemLevel(WorldItemDefinition->LootLevelData, WorldLevel);
			}

			UE_LOG(LogFortLoot, Verbose, TEXT("Dropping %s (Count: %i, CountMultiplier: %i, ItemLevel: %i"), *UKismetTextLibrary::Conv_TextToString(ItemDefinition->GetDisplayName(false)), PickedLootPackageData->Count, CountMultiplier, ItemLevel);

			int32 CountLeft = CountMultiplier * PickedLootPackageData->Count;

			while (CountLeft > 0)
			{
				const int32 StackCount = FMath::Min(CountLeft, ItemDefinition->GetMaxStackSize(nullptr));
				OutLootToDrop.Add(FFortItemEntry(ItemDefinition, StackCount, ItemDefinition->ClampItemLevel(FMath::Max(ItemLevel, 0)), 1.0f, 0));
				CountLeft -= StackCount;
			}
		}
		else
		{
			UE_LOG(LogFortLoot, Warning, TEXT("%s"), *FString::Printf(TEXT("Failed to load loot package %s."), *PickedLootPackageData->LootPackageID.ToFString()));
		}
	}

	if (bAllowBonusDrops && AbilitySystemInterface)
	{
		//if (UAbilitySystemComponent* AbilitySystemComponent = AbilitySystemInterface->GetAbilitySystemComponent())
		//{
		//	static const FGameplayEffectAttributeCaptureDefinition DoubleLootRollCaptureDef(FGameplayAttribute(FindFieldChecked<UProperty>(UFortPlayerAttrSet::StaticClass(), TEXT("DoubleLootRollChance"))), EGameplayEffectAttributeCaptureSource::Source, true);

		//	FGameplayEffectAttributeCaptureSpec CaptureSpec(DoubleLootRollCaptureDef);
		//	AbilitySystemComponent->CaptureAttributeForGameplayEffect(CaptureSpec);

		//	if (CaptureSpec.HasValidCapture())
		//	{
		//		FGameplayTagContainer SourceTags;
		//		AbilitySystemComponent->GetOwnedGameplayTags(SourceTags);
		//		SourceTags.AppendTags(StaticGameplayTags);

		//		FAggregatorEvaluateParameters EvaluateParameters;
		//		EvaluateParameters.SourceTags = &SourceTags;

		//		float DoubleLootRollChance = 0.0f;
		//		if (CaptureSpec.AttemptCalculateAttributeMagnitude(EvaluateParameters, DoubleLootRollChance))
		//		{
		//			const float RandomValue = ReservedRandomValues ? ReservedRandomValues->GetNextFractional() : FMath::FRand();
		//			if (DoubleLootRollChance > 0.0f && RandomValue <= DoubleLootRollChance)
		//			{
		//				PickLootDropsFromLootPackage(OutLootToDrop, LootPackageName, WorldLevel, LootPackageCategory, AbilitySystemInterface, ReservedRandomValues, StaticGameplayTags, false);
		//			}
		//		}
		//	}
		//}
	}
}
