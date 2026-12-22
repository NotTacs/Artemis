#include "pch.h"
#include "../../Public/Building/BuildingContainer.h"
#include "../../Public/Items/FortLootTier.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "../../Public/Items/FortLootPackage.h"
#include "FortniteGame/Source/FortniteAI/Public/Athena/AI/Systems/AthenaAIServiceLoot.h"

void BuildingContainer::SetContainerSearched(ABuildingContainer* __this, AFortPawn* Searcher)
{
	Originals::SetContainerSearched(__this, Searcher);
	BuildingContainer::OnCeaseRelevant(__this);
}

void BuildingContainer::UninitializeTierGroupData(ABuildingContainer* __this)
{
	if (!__this->GetWorld())
	{
		return;
	}

	__this->ContainerLootTierKey = FName(L"None", EFindName::FNAME_Find);
	__this->SetReplicatedLootTier(INDEX_NONE);
	__this->bLootSpawningUpdated = false;
}

void BuildingContainer::InitializeTierGroupData(ABuildingContainer* __this, EFortBuildingPersistentState PersistentState, bool bFirstUnInitialize)
{
	UWorld* World = __this->GetWorld();
	if (!ensure(World))
	{
		return;
	}

	if (bFirstUnInitialize)
	{
		BuildingContainer::UninitializeTierGroupData(__this);
	}

	if (__this->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	const bool bSpawnAllLoot = false;
	float ExistenceThreshold = bSpawnAllLoot ? 1.0f : 0.0f;

	AFortWorldManager* WorldManager = AFortWorldManager::Get(World);

	if (PersistentState == EFortBuildingPersistentState::New)
	{
		EFortBuildingPersistentState StateToRegister = EFortBuildingPersistentState::New;

		if (!__this->SearchLootTierGroup.IsNone())
		{
			ExistenceThreshold = 1.0f;

			int32 LootTier = INDEX_NONE;

			if (!__this->SearchLootTierChosenQuotaInfo.LootTierKey.IsNone())
			{
				__this->ContainerLootTierKey = __this->SearchLootTierChosenQuotaInfo.LootTierKey;
				LootTier = __this->SearchLootTierChosenQuotaInfo.LootTier;
			}
			else
			{
				FName TierGroup = __this->SearchLootTierGroup;
				if (AFortGameMode* FortGameMode = Cast<AFortGameMode>(World->AuthorityGameMode))
				{
					TierGroup = FortGameMode->RedirectLootTierGroup(TierGroup);
				}

				const int32 WorldLevel = WorldManager ? WorldManager->GetWorldLevel() : INDEX_NONE;
				UFortLootTier::ChooseUnquotaedLootTierKey(__this->ContainerLootTierKey, LootTier, TierGroup, WorldLevel, nullptr, INDEX_NONE, __this->StaticGameplayTags);
			}

			__this->SetReplicatedLootTier(LootTier);
			__this->SelectMeshSet(LootTier);

			static const FString ContextString(TEXT("ABuildingContainer::InitializeTierGroupData"));
			if (!bSpawnAllLoot && !__this->bAlwaysMaintainLoot && !UFortLootTier::WillLootTierDropLoot(__this->ContainerLootTierKey, ContextString, nullptr))
			{
				__this->ContainerLootTierKey = FName(L"None", EFindName::FNAME_Find);
				StateToRegister = EFortBuildingPersistentState::Searched;
				__this->SetContainerSearched(nullptr);

				if (!__this->bAlwaysShowContainer)
				{
					ExistenceThreshold = 0.0f;
				}
			}
		}

		if (__this->bPersistToWorld && WorldManager && (__this->AltMeshIdx != INDEX_NONE || StateToRegister == EFortBuildingPersistentState::Searched))
		{
			WorldManager->RegisterActorState(__this, StateToRegister, __this->AltMeshIdx != INDEX_NONE);
		}

		if (__this->SavedReservedRandomValueResult > ExistenceThreshold)
		{
			__this->HideContainer();
			__this->ContainerLootTierKey = FName(L"None", EFindName::FNAME_Find);
		}
	}
	else
	{
		if (__this->ContainerLootTierKey.IsNone())
		{
			const int32 WorldLevel = WorldManager ? WorldManager->GetWorldLevel() : INDEX_NONE;

			int32 LootTier = INDEX_NONE;
			UFortLootTier::ChooseUnquotaedLootTierKey(__this->ContainerLootTierKey, LootTier, __this->SearchLootTierGroup, WorldLevel, nullptr, INDEX_NONE, __this->StaticGameplayTags);
			__this->SetReplicatedLootTier(LootTier);
			__this->SelectMeshSet(LootTier);
		}
		else
		{
			const int32 LootTier = UFortLootTier::FindLootTierFromKey(__this->ContainerLootTierKey);
			__this->SetReplicatedLootTier(LootTier);
			__this->SelectMeshSet(LootTier);
		}

		if (PersistentState == EFortBuildingPersistentState::Searched)
		{
			__this->SetContainerSearched(nullptr);
		}
	}

	__this->bLootSpawningUpdated = true;
}

void BuildingContainer::ModifyLootDrops(ABuildingContainer* __this, TArray<FFortItemEntry>& PickedLootList, AFortPlayerController* FortPC)
{
	AFortGameStateAthena* GameStateAthena = __this->GetWorld() ? Cast<AFortGameStateAthena>(__this->GetWorld()->GameState) : nullptr;
	if (!GameStateAthena)
	{
		return;
	}

	PickedLootList.RemoveAll([GameStateAthena](const FFortItemEntry& ItemEntry)
		{
			const UFortItemDefinition* ItemDefinition = ItemEntry.ItemDefinition;
			return ItemDefinition && !GameStateAthena->AllowLootItem(const_cast<UFortItemDefinition*>(ItemDefinition));
		});
}

bool BuildingContainer::SpawnLoot(ABuildingContainer* __this, AFortPlayerPawn* PlayerPawn, const EFortPickupSourceTypeFlag InSourceTypeFlag, const EFortPickupSpawnSource InSpawnSource, const bool bInOption)
{
	UE_LOG(LogFortLoot, Verbose, TEXT("ABuildingContainer::SpawnLoot() >>> START called on %s (%s)"), *__this->GetName(), *UKismetSystemLibrary::GetPathName(__this));

	UWorld* World = __this->GetWorld();
	if (__this->GetLocalRole() == ENetRole::ROLE_Authority && !ensure(World))
	{
		return false;
	}

	if (__this->GetLocalRole() < ENetRole::ROLE_Authority || !__this->IsAllowedToSpawnLoot())
	{
		return false;
	}

	__this->ForceNetUpdate();

	bool bSpawnedLoot = false;
	AFortPlayerController* PlayerController = PlayerPawn ? Cast<AFortPlayerController>(PlayerPawn->GetController()) : nullptr;

	if (!__this->IsAlreadySearched())
	{
		AFortWorldManager* WorldManager = AFortWorldManager::GetCurrent(World);

		const FVector Location = __this->GetTransform().TransformPosition(__this->bUseLootProperties_Athena ? __this->LootSpawnLocation_Athena : __this->LootSpawnLocation);
		const FVector AbsoluteLootTossDirection = (__this->K2_GetActorRotation() + __this->LootTossDirection_Athena).Vector();

		FName LootTierKey = __this->ContainerLootTierKey;
		const int32 WorldLevel = WorldManager ? WorldManager->GetWorldLevel() : INDEX_NONE;

		if (PlayerPawn)
		{
			FGameplayTagContainer PlayerTags;
			if (const IGameplayTagAssetInterface* TagInterface = Cast<IGameplayTagAssetInterface>(PlayerPawn))
			{
				TagInterface->GetOwnedGameplayTagsNative(PlayerTags);
			}

			for (const FLootTierGroupTagOverride& TagOverride : __this->LootTierGroupTagOverrideData)
			{
				if (TagOverride.IsEnabled.GetValueAtLevel(0) > 0.0f && !TagOverride.OverrideLootTierGroup.IsNone() && TagOverride.PlayerTagQuery.Matches(PlayerTags))
				{
					int32 OverrideLootTier = INDEX_NONE;
					UFortLootTier::ChooseUnquotaedLootTierKey(LootTierKey, OverrideLootTier, TagOverride.OverrideLootTierGroup, WorldLevel, nullptr, INDEX_NONE, __this->StaticGameplayTags);
					break;
				}
			}
		}

		if (!LootTierKey.IsNone())
		{
			TArray<FFortItemEntry> LootToDrop;
			UFortLootPackage::PickLootDrops(LootToDrop, WorldLevel, LootTierKey, Cast<IAbilitySystemInterface>(PlayerPawn), nullptr, __this->StaticGameplayTags, true, false);
			ModifyLootDrops(__this, LootToDrop, PlayerController);

			__this->HighestRarity = EFortRarity::Common;

			for (int32 LootIndex = 0; LootIndex < LootToDrop.Num(); ++LootIndex)
			{
				FFortItemEntry& LootEntry = LootToDrop[LootIndex];

				UFortWorldItemDefinition* WorldItemDefinition = Cast<UFortWorldItemDefinition>(LootEntry.ItemDefinition);
				if (!WorldItemDefinition)
				{
					UE_LOG(LogFortBuilding, Warning, TEXT("Attempted to spawn non-world item %s!"), *UKismetSystemLibrary::GetPathName(LootEntry.ItemDefinition));
					continue;
				}

				__this->HighestRarity = FMath::Max(__this->HighestRarity, WorldItemDefinition->GetRarity());

				if (WorldItemDefinition->GetItemType() == EFortItemType::WeaponMelee || WorldItemDefinition->GetItemType() == EFortItemType::WeaponRanged)
				{
					LootEntry.SetDurability(WorldItemDefinition->GetMaxDurability(LootEntry.GetItemLevel()) * __this->LootedWeaponsDurabilityModifier);
					LootEntry.SetStateValue<int32>(EFortItemEntryState::DurabilityInitialized, 1);
				}

				FortPickupCreationData CreationData(World, LootEntry, Location, FRotator::ZeroRotator, nullptr, AFortPickupAthena::StaticClass(), __this, true, InSourceTypeFlag, InSpawnSource, true);

				AFortPickup* Pickup = AFortPickup::CreateFromData(CreationData);
				if (!Pickup)
				{
					continue;
				}

				if (__this->bUseLootProperties_Athena || __this->bForceTossLootOnSpawn || !PlayerPawn)
				{
					const FVector TossVelocity = AFortPickup::CalculatePickupTossVelocity(__this->LootTossSpeed_Athena, AbsoluteLootTossDirection, __this->LootTossConeHalfAngle_Athena, -1.0f);
					Pickup->TossPickupInDirection(TossVelocity, __this, false, __this->bForceHidePickupMinimapIndicator);
				}
				else
				{
					const FVector StartDirection = FMath::VRandCone(FVector::UpVector, FMath::DegreesToRadians(15.0f));
					Pickup->SetPickupTarget(PlayerPawn, Pickup->GetFlyTime() + LootIndex * 0.2f, StartDirection, true);
				}

				if (UFortWeaponItemDefinition* WeaponItemDefinition = Cast<UFortWeaponItemDefinition>(WorldItemDefinition))
				{
					UFortKismetLibrary::CreateTossAmmoPickupForWeaponItemDefinitionAtLocation(__this, WeaponItemDefinition, __this->StaticGameplayTags, Location, InSourceTypeFlag, InSpawnSource);
				}

				__this->OnPickupSpawn(Pickup, PlayerController);
				bSpawnedLoot = true;
			}
		}

		if (AFortPlayerStateZone* PlayerStateZone = PlayerPawn ? Cast<AFortPlayerStateZone>(PlayerPawn->PlayerState) : nullptr)
		{
			PlayerStateZone->ModifyReplicatedStatValues(EFortReplicatedStat::ContainersLooted, 1, 1, __this->GetActorLocation());
		}

		if (__this->LootNoiseRange > 0.0f && PlayerPawn)
		{
			UFortAIFunctionLibrary::MakeNoiseEventAtLocation(PlayerPawn, __this->LootNoiseRange, __this->GetActorLocation(), FName(L"None", EFindName::FNAME_Find));
		}

		if (!__this->bDestroyed)
		{
			__this->SetContainerSearched(PlayerPawn);

			if (__this->bPersistToWorld && WorldManager)
			{
				WorldManager->RegisterActorState(__this, EFortBuildingPersistentState::Searched, false);
			}

			if (__this->ShouldDestroyContainerOnSearch())
			{
				__this->Die(UFortGlobals::GameplayTags()->EffectInstantDeathSilent(), nullptr, nullptr, nullptr);
			}
		}
	}

	if (PlayerPawn)
	{
		__this->SearchBounceData.BounceNormal = PlayerPawn->GetActorLocation() - __this->GetActorLocation();
		__this->SearchBounceData.BounceNormal.Z = 0.0;
		__this->SearchBounceData.BounceNormal.Normalize();
		__this->SearchBounceData.SearchAnimationCount++;
		__this->BounceContainer();
	}

	return bSpawnedLoot;
}

void BuildingContainer::OnBecomeRelevant(ABuildingContainer* __this)
{
	UE_LOG(LogFortBuilding, Verbose, TEXT("ABuildingContainer::OnBecomeRelevant() >>> START called on %s (%s)"), *__this->GetName(), *UKismetSystemLibrary::GetPathName(__this));
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || __this->bDestroyed)
	{
		return;
	}

	if (UFortGlobals::IsInAthena(__this) && __this->bStartAlreadySearched_Athena)
	{
		if (!__this->IsAlreadySearched() && __this->IsAllowedToSpawnLoot())
		{
			SpawnLoot(__this, nullptr, EFortPickupSourceTypeFlag::FloorLoot, EFortPickupSpawnSource::Unset, false);
		}

		return;
	}

	if (UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this))
	{
		AthenaAIServiceLoot::RegisterChestLoot(LootService, __this, __this->IsAlreadySearched() ? ELootElementState::Unavailable : ELootElementState::Available);
	}
}

void BuildingContainer::OnCeaseRelevant(ABuildingContainer* __this)
{
	if (__this->GetLocalRole() == ENetRole::ROLE_Authority)
	{
		if (UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this))
		{
			AthenaAIServiceLoot::UnregisterChestLoot(LootService, __this);
		}
	}
}

bool BuildingContainer::AthenaPostApplyPlaylistDataTables(ABuildingContainer* __this, bool bReInitializeTierGroups)
{
	__this->bAthenaPostApplyPlaylistDataTables = true;

	AFortGameStateAthena* GameStateAthena = Cast<AFortGameStateAthena>(__this->GetWorld()->GameState);

	if (bReInitializeTierGroups)
	{
		for (int32 UpgradeIndex = 0; UpgradeIndex < __this->PotentialRandomUpgrades.Num(); ++UpgradeIndex)
		{
			FRandomUpgradeData& RandomUpgrade = __this->PotentialRandomUpgrades[UpgradeIndex];
			if (RandomUpgrade.LootTierGroupIfApplied.IsNone() || !RandomUpgrade.EvaluateEnabledWithCalendarState(GameStateAthena))
			{
				continue;
			}

			const float ChanceToApply = RandomUpgrade.ChanceToApplyPerContainer.GetValueAtLevel(0);
			if (ChanceToApply > 0.0f && FMath::FRand() * 100.0f <= ChanceToApply)
			{
				__this->SearchLootTierGroup = RandomUpgrade.LootTierGroupIfApplied;
				__this->SetChosenRandomUpgrade(UpgradeIndex);
				__this->OnAuthorityRandomUpgradeApplied(__this->SearchLootTierGroup);
				break;
			}
		}
	}

	if (bReInitializeTierGroups && !__this->bDestroyed)
	{
		InitializeTierGroupData(__this, __this->IsAlreadySearched() ? EFortBuildingPersistentState::Searched : EFortBuildingPersistentState::New, true);
	}

	__this->bLootSpawningUpdated = true;

	if (!__this->bDestroyed)
	{
		OnBecomeRelevant(__this);
	}

	return true;
}

void BuildingContainer::LoadModule()
{
	FMemoryLibrary::VFTHook(ABuildingContainer::GetDefaultObj()->VTable, 0x1F5, InitializeTierGroupData);
	FMemoryLibrary::VFTHook(ABuildingContainer::GetDefaultObj()->VTable, 0x1F6, UninitializeTierGroupData);
	FMemoryLibrary::VFTHook(ABuildingContainer::GetDefaultObj()->VTable, 0x1F9, SetContainerSearched, Originals::SetContainerSearched);
	FMemoryLibrary::DetourHook(0x617CCBC, SpawnLoot);
	FMemoryLibrary::VFTHook(ABuildingContainer::GetDefaultObj()->VTable, 0x1FC, OnBecomeRelevant);
	FMemoryLibrary::VFTHook(ABuildingContainer::GetDefaultObj()->VTable, 0x1FD, OnCeaseRelevant);
	FMemoryLibrary::DetourHook(0x616a788, AthenaPostApplyPlaylistDataTables);
}