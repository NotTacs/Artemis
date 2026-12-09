#include "pch.h"
#include "../../Public/Athena/FortGameModeAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortInventoryOwnerInterface.h"
#include "FortniteGame\Source\FortniteGame\Public\FortLevelSaveComponent.h"
#include "../../Public/FortGameModeZone.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\AthenaAISettings.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\AthenaAIPerceptionManager.h"
#include "../../Public/Athena/FortAthenaMapInfo.h"

void FortGameModeAthena::FinishWorldInitialization(AFortGameModeAthena* __this, AFortWorldManager* WorldManager)
{
	static void (*FortGameMode__FinishWorldInitialization)(AFortGameMode * __this, AFortWorldManager * WorldManager) = decltype(FortGameMode__FinishWorldInitialization)(AFortGameMode::GetDefaultObj()->VTable[0x15A]);
	FortLevelSaveComponent::RestoreFilteredPlaysetRecords();
	FortGameMode__FinishWorldInitialization(__this, WorldManager);
	FName DefaultPlaylistSolo = UKismetStringLibrary::Conv_StringToName(CREATIVE ? L"playlist_playgroundv2" : L"playlist_defaultsolo");
	if (__this->CurrentPlaylistName.IsNone())
	{
		static void (*FortGameMode__SetCurrentPlaylistName)(AFortGameMode * __this, FName) = decltype(FortGameMode__SetCurrentPlaylistName)(__this->VTable[0x12E]);
		FortGameMode__SetCurrentPlaylistName(__this, DefaultPlaylistSolo);
	}
	TSharedPtr<FJsonObject> JsonObject = MakeShared<FJsonObject>();
	OnGivenMatchAssignment(__this, true, JsonObject);
	Originals::FinishWorldInitialization(__this, WorldManager);

	if (__this->bIsPlaylistDataLoaded)
	{
		ScheduleWorldFinishInitialization_PostLoad(__this);
		return;
	}

	OnPlaylistDataLoadedDelegateHandle = AFortGameModeAthena::NotifyPlaylistDataLoaded().AddWeakLambda(__this, [__this](AFortGameModeAthena* GameMode)
	{
		OnPlaylistDataLoaded(__this);
	});
}

void FortGameModeAthena::OnPlaylistDataLoaded(AFortGameModeAthena* __this)
{
	AFortGameModeAthena::NotifyPlaylistDataLoaded().Remove(OnPlaylistDataLoadedDelegateHandle);
	OnPlaylistDataLoadedDelegateHandle.Reset();
	ScheduleWorldFinishInitialization_PostLoad(__this);
}

void FortGameModeAthena::ScheduleWorldFinishInitialization_PostLoad(AFortGameModeAthena* __this)
{
	FTimerManager* TimerManager = FTimerManager::Get(__this);
	if (!TimerManager)
	{
		FortGameModeZone::OnWorldFinishInitialization_PostLoad(__this);
		return;
	}

	FTimerHandle PostLoadTimerHandle{};
	TimerManager->SetTimer(PostLoadTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this]()
	{
		FortGameModeZone::OnWorldFinishInitialization_PostLoad(__this);
	}), 0.01f, false);
}

void FortGameModeAthena::OverrideAISettings(AFortGameModeAthena* __this, UAthenaAISettings* NewAISettings)
{
	__this->AISettings = NewAISettings;

	AthenaAISettings::DamagedHearingRangeStatic = NewAISettings->DamagedHearingRange;
	NewAISettings->MaxNPCHearingRange = FMath::Max(NewAISettings->MaxNPCHearingRange, 0.0f);
	AthenaAISettings::MaxNPCHearingRangeStatic = NewAISettings->MaxNPCHearingRange;
	NewAISettings->MaxPerceptualStimuliAge = FMath::Max(NewAISettings->MaxPerceptualStimuliAge, 0.0f);
	AthenaAISettings::MaxPerceptualStimuliAgeStatic = NewAISettings->MaxPerceptualStimuliAge;

	UWorld* World = __this->GetWorld();
	if (!World)
	{
		return;
	}

	if (NewAISettings->NavigationSystemConfig)
	{
		World->SpawnActor<AAthenaNavSystemConfigOverride>(NewAISettings->NavigationSystemConfig);
	}

	if (UAthenaAISystem* AISystem = Cast<UAthenaAISystem>(World->AISystem))
	{
		if (AISystem->PerceptionManager)
		{
			AthenaAIPerceptionManager::OnAISettingsUpdated(AISystem->PerceptionManager, NewAISettings);
		}
	}
}

void FortGameModeAthena::OnGivenMatchAssignment(AFortGameModeAthena* __this, bool bSuccess, TSharedPtr<FJsonObject>& MatchOptions)
{
	static void (*FortGameMode__OnGivenMatchAssignment)(AFortGameModeAthena * __this, bool bSuccess, TSharedPtr<FJsonObject>& MatchOptions) = decltype(FortGameMode__OnGivenMatchAssignment)(AFortGameMode::GetDefaultObj()->VTable[0x184]);
	FortGameMode__OnGivenMatchAssignment(__this, bSuccess, MatchOptions);
	AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(__this->GameState);
	UFortGameInstance* OwningGameInstance = Cast<UFortGameInstance>(UWorld::GetWorld()->OwningGameInstance);
	if (GameState)
	{
		UFortPlaylistAthena* Playlist = OwningGameInstance->PlaylistManager->GetAthenaPlaylist(__this->CurrentPlaylistName);
		GameState->CurrentPlaylistInfo.BasePlaylist = Playlist;
		GameState->CurrentPlaylistInfo.PlaylistReplicationKey++;
		GameState->CurrentPlaylistInfo.MarkArrayDirty();

		GameState->OnRep_CurrentPlaylistInfo();
		GameState->CurrentPlaylistId = __this->CurrentPlaylistId;
		GameState->OnRep_CurrentPlaylistId();

		if (Playlist->AISettings)
		{
			OverrideAISettings(__this, Playlist->AISettings);
		}

		if (!__this->AIGoalManager)
		{
			__this->CreateAIGoalManager();
		}

		if (__this->AISettings)
		{
			__this->AISettings->AIServices[1] = UAthenaAIServicePlayerBots::StaticClass();
		}

		__this->WarmupRequiredPlayerCount = 1;

		/*SCUFFED CODE HERE BECAUSE LATE INJECT ON NON SESSIONS*/
		UFortGameInstance* GameInstance = Cast<UFortGameInstance>(UWorld::GetWorld()->OwningGameInstance);
		if (GameInstance)
		{
			GameInstance->SidecarSys = NewObject<USidecarSys>(GameInstance);
		}

		UE_LOG(LogArtemis, Log, TEXT("AFortGameModeAthena::OnGivenMatchAssignment Initialied Playlist to %s"), *Playlist->GetName());

		UCurveTable* AthenaGameDataTable = Playlist->GameData.LoadSynchronus();
		for (auto& [RowName, Curve] : AthenaGameDataTable->GetRowMap<FSimpleCurve>())
		{
			if (RowName.ToString() == "Default.SafeZone.Damage")
			{
				for (auto& Key : Curve->Keys)
				{
					if (Key.Time == 0) Key.Value = 0;
				}
			}
		}

		UE_LOG(LogFort, Log, TEXT("Patched %s"), *AthenaGameDataTable->GetName());

		TArray<UObject*> Playsets = UFortKismetLibrary::JonLHack_GetAllObjectsOfClassFromPath(L"/Game/Playsets/", UFortPlaysetItemDefinition::StaticClass());
		for (auto& Playset : Playsets)
		{
			printf("Cleared.\n");
			Playset->ClearPendingKill();
		}
	}
}

bool FortGameModeAthena::ReadyToStartMatch_Implementation(AFortGameModeAthena* __this)
{
	static bool (*FortGameMode__ReadyToStartMatch_Implementation)(AFortGamePvPBase * __this) = decltype(FortGameMode__ReadyToStartMatch_Implementation)(AFortGamePvPBase::GetDefaultObj()->VTable[0x113]);

	if (__this->bWorldIsReady && __this->MatchState == *reinterpret_cast<FName*>(InSDKUtils::GetImageBase() + 0xB418188)
		&& __this->CountReadyPlayers(false) >= __this->WarmupRequiredPlayerCount && FortGameMode__ReadyToStartMatch_Implementation(__this))
		return true;
	return false;
}

APawn* FortGameModeAthena::SpawnDefaultPawnFor_Implementation(AFortGameModeAthena* __this, AFortPlayerControllerAthena* NewPlayer, AActor* StartSpot)
{
	static APawn* (*FortGameMode__SpawnDefaultPawnFor)(AFortGameMode * __this, AFortPlayerControllerAthena * NewPlayer, AActor * StartSpot) = decltype(FortGameMode__SpawnDefaultPawnFor)(AFortGameMode::GetDefaultObj()->VTable[0xD8]);

	AFortPlayerState* FortPlayerState = Cast<AFortPlayerState>(NewPlayer->PlayerState);
	if (FortPlayerState && FortPlayerState->WorldPlayerId == -1)
	{
		FortPlayerState->WorldPlayerId = (int16)FortPlayerState->PlayerId;
	}

	return FortGameMode__SpawnDefaultPawnFor(__this, NewPlayer, StartSpot);
}

void FortGameModeAthena::StartNewSafeZonePhase(AFortGameModeAthena* __this, int32 NewSafeZonePhase)
{
	printf(__FUNCTION__"\n");
	Originals::StartNewSafeZonePhase(__this, NewSafeZonePhase);
	AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(__this->GameState);
	AFortSafeZoneIndicator* SafeZoneIndicator = __this->SafeZoneIndicator;
	if (!GameState || !GameState->MapInfo || !SafeZoneIndicator || SafeZoneIndicator->bSafezoneEventDriven)
		return;
	const int32 Phase = __this->SafeZonePhase;
	float WaitTime = GameState->MapInfo->SafeZoneDefinition.WaitTimeCached.IsValidIndex(Phase) ? GameState->MapInfo->SafeZoneDefinition.WaitTimeCached[Phase] : 0.f;
	float ShrinkTime = GameState->MapInfo->SafeZoneDefinition.ShrinkTimeCached.IsValidIndex(Phase) ? GameState->MapInfo->SafeZoneDefinition.ShrinkTimeCached[Phase] : 0.f;

	SafeZoneIndicator->SafeZoneStartShrinkTime = GameState->GetServerWorldTimeSeconds() + WaitTime;
	SafeZoneIndicator->SafeZoneFinishShrinkTime = SafeZoneIndicator->SafeZoneStartShrinkTime + ShrinkTime;
}

void FortGameModeAthena::FinishRestartPlayer(AFortGameModeAthena* __this, AController* NewPlayer, const FRotator& StartRotation)
{
	Originals::FinishRestartPlayer(__this, NewPlayer, StartRotation);
	if (NewPlayer->IsA(AFortAthenaAIBotController::StaticClass()))
		return;
	AFortPlayerStateAthena* FortPlayerState = Cast<AFortPlayerStateAthena>(NewPlayer->PlayerState);
	const bool bInitialSpawn = !FortPlayerState->DeathInfo.bInitialized;
	TArray<FItemAndCount> StartingItems = __this->GetStartingItems(bInitialSpawn, NewPlayer);
	IFortInventoryOwnerInterface* InventoryOwner = Cast<IFortInventoryOwnerInterface>(NewPlayer);
	for (auto& StartingItem : StartingItems)
	{
		if (StartingItem.Count > 0 && StartingItem.Item) {
			if (NewPlayer->IsA(AFortPlayerControllerAthena::StaticClass()) && StartingItem.Item->IsA(UFortSmartBuildingItemDefinition::StaticClass()))
				continue;
			UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, Cast<UFortWorldItemDefinition>(StartingItem.Item), {}, StartingItem.Count, false, -1, -1, false);
		}
	}
	if (NewPlayer->IsA(AFortPlayerControllerAthena::StaticClass()))
	{
		FFortAthenaLoadout CosmeticLoadout = ((AFortPlayerControllerAthena*)NewPlayer)->CosmeticLoadoutPC;
		UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, CosmeticLoadout.Pickaxe->WeaponDefinition, {}, 1, false, -1, -1, false);
		UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, UObject::StaticLoadObject<UFortWorldItemDefinition>("/Game/Athena/Items/Consumables/Shields/Athena_Shields.Athena_Shields"), {}, 2, true, -1, -1, false);
	}

	static bool bFirst = false;
	if (!bFirst) /*TOOD: Move block to a better spot.*/
	{
		UAthenaAIServicePlayerBots* AIServicePlayerBots = UAthenaAIBlueprintLibrary::GetAIServicePlayerBots(UWorld::GetWorld());

		TArray<AFortPoiVolume*> Volumes;
		UGameplayStatics::GetAllActorsOfClass(UWorld::GetWorld(), AFortPoiVolume::StaticClass(), (TArray<AActor*>*) & Volumes);

		for (auto volume : Volumes)
		{
			FCachedPOIVolumeLocations Loc{};
			Loc.bEQSQueryPending = false;
			printf("navMeshLoc: %s\n", volume->K2_GetActorLocation().ToString().c_str());
			Loc.NavMeshLocations.Add(volume->K2_GetActorLocation());
			Loc.POIVolume = volume;
			AIServicePlayerBots->CachedValidPOIVolumeLocations.Add(Loc);
		}

		for (auto& idk : AIServicePlayerBots->OnGroundTagQueryPOIList)
		{
			for (auto volume : Volumes)
			{
				if (volume->ContainsLocationTag(idk.POIFilterQuery.TagDictionary[0]))
				{

					idk.ValidPOIVolumeList.Add(volume);
				}
			}
		}

		for (auto& idk : AIServicePlayerBots->BattleBusTagQueryPOIList)
		{
			for (auto volume : Volumes)
			{
				if (volume->ContainsLocationTag(idk.POIFilterQuery.TagDictionary[0]))
				{

					idk.ValidPOIVolumeList.Add(volume);
				}
			}
		}

		for (auto& idk : AIServicePlayerBots->SecondaryBattleBusTagQueryPOIList)
		{
			for (auto volume : Volumes)
			{
				if (volume->ContainsLocationTag(idk.POIFilterQuery.TagDictionary[0]))
				{

					idk.ValidPOIVolumeList.Add(volume);
				}
			}
		}

		Volumes.Free();

		TArray<ABuildingFoundation*> Foundations;
		UGameplayStatics::GetAllActorsOfClass(UWorld::GetWorld(), ABuildingFoundation::StaticClass(), (TArray<AActor*>*) & Foundations);

		for (auto foundation : Foundations)
		{
			AIServicePlayerBots->CachedBuildingFoundations.Add(foundation);
		}

		Foundations.Free();

		AIServicePlayerBots->DebugMinimapData.DebugMinimapIconBrush.ResourceObject = UObject::StaticLoadObject<UTexture2D>("/Game/Athena/HUD/Spectator/DeimosRiftMapIcon.DeimosRiftMapIcon");
		AIServicePlayerBots->DebugMinimapData.DebugMinimapIconBrush.ImageSize = FVector2D(36, 36);
		AIServicePlayerBots->DebugMinimapData.DebugMinimapIconScale = FVector2D(0.5, 0.5);

		bFirst = true;
	}
}

void FortGameModeAthena::CreateAIDirector(AFortGameModeAthena* __this)
{
	if (!__this->AISettings || !__this->AISettings->bAllowAIDirector)
	{
		return;
	}

	FortGameModeZone::CreateAIDirector(__this);

	Originals::CreateAIDirector(__this);
}

void FortGameModeAthena::ApplyPlaylistLootTables(AFortGameModeAthena* __this)
{
	PerformLootTableSyncLoadForActiveGameFeaturePlugins(__this);
	__this->ValidateLootData();

	__this->OnPlaylistLootTablesAppliedDelegate.Broadcast();
}

void FortGameModeAthena::PerformLootTableSyncLoadForActiveGameFeaturePlugins(AFortGameModeAthena* __this)
{
	AFortGameStateAthena* FortGameState = Cast<AFortGameStateAthena>(__this->GameState);
	if (!FortGameState)
	{
		return;
	}

	const FGameplayTagContainer PlaylistContextTags = FortGameState->GetAthenaPlaylistContextTags();

	TArray<FSoftObjectPath> PathsToLoad;
	UGameFeaturesSubsystem::Get().ForEachActiveGameFeature<UFortGameFeatureData>([__this, &PlaylistContextTags, &PathsToLoad](const UFortGameFeatureData* GameFeatureData)
		{
			ProcessAsyncLootDataForGameFeatureData(__this, GameFeatureData, PlaylistContextTags, PathsToLoad);
			ProcessAsyncRangedLoadDataTablesForGameFeatureData(__this, GameFeatureData, PlaylistContextTags, PathsToLoad);
		});

	if (PathsToLoad.Num() > 0)
	{
		UFortAssetManager::Get()->GetStreamableManager().RequestSyncLoad(PathsToLoad);
	}
}

void FortGameModeAthena::HandlePostLoadedStreamingGameFeatureData(AFortGameModeAthena* __this)
{
	__this->StreamHandle.Reset();
	__this->ValidateLootData();
}

void FortGameModeAthena::ProcessAsyncRangedLoadDataTablesForGameFeatureData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData, const FGameplayTagContainer& PlaylistContextTags, TArray<FSoftObjectPath>& OutPathsToLoad)
{
	if (!GameFeatureData)
	{
		return;
	}

	TSoftObjectPtr<UDataTable> RangedWeapons;
	GameFeatureData->GetPlaylistOverrideRangedWeaponsSoftPtr(PlaylistContextTags, RangedWeapons);
	if (RangedWeapons.IsNull())
	{
		RangedWeapons = GameFeatureData->GetDefaultRangedWeaponsSoftPtr();
	}

	if (RangedWeapons.IsNull())
	{
		return;
	}

	__this->GameFeaturesStreamingRangedWeaponData.AddUnique(GameFeatureData);
	if (!RangedWeapons.Get())
	{
		OutPathsToLoad.AddUnique(RangedWeapons.ToSoftObjectPath());
	}
}

void FortGameModeAthena::ProcessAsyncLootDataForGameFeatureData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData, const FGameplayTagContainer& PlaylistContextTags, TArray<FSoftObjectPath>& OutPathsToLoad)
{
	if (!GameFeatureData)
	{
		return;
	}

	TArray<TSoftObjectPtr<UDataTable>> LootTierData;
	TArray<TSoftObjectPtr<UDataTable>> LootPackageData;
	GameFeatureData->GetLootTierDataForPlaylist(PlaylistContextTags, LootTierData);
	GameFeatureData->GetLootPackageDataForPlaylist(PlaylistContextTags, LootPackageData);

	for (const TSoftObjectPtr<UDataTable>& TierData : LootTierData)
	{
		if (TierData.IsNull())
		{
			continue;
		}

		__this->GameFeatureLootTierData.AddUnique(TierData);
		if (!TierData.Get())
		{
			OutPathsToLoad.AddUnique(TierData.ToSoftObjectPath());
		}
	}

	for (const TSoftObjectPtr<UDataTable>& PackageData : LootPackageData)
	{
		if (PackageData.IsNull())
		{
			continue;
		}

		__this->GameFeatureLootPackageData.AddUnique(PackageData);
		if (!PackageData.Get())
		{
			OutPathsToLoad.AddUnique(PackageData.ToSoftObjectPath());
		}
	}
}

void FortGameModeAthena::PerformAsyncLoadForGameFeatureLootData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData)
{
	AFortGameStateAthena* FortGameState = Cast<AFortGameStateAthena>(__this->GameState);
	if (!GameFeatureData || !FortGameState)
	{
		return;
	}

	const FGameplayTagContainer PlaylistContextTags = FortGameState->GetAthenaPlaylistContextTags();

	TArray<FSoftObjectPath> PathsToLoad;
	ProcessAsyncLootDataForGameFeatureData(__this, GameFeatureData, PlaylistContextTags, PathsToLoad);
	ProcessAsyncRangedLoadDataTablesForGameFeatureData(__this, GameFeatureData, PlaylistContextTags, PathsToLoad);

	if (PathsToLoad.Num() == 0)
	{
		HandlePostLoadedStreamingGameFeatureData(__this);
		return;
	}

	__this->StreamHandle = UFortAssetManager::Get()->LoadAssetList(PathsToLoad, FStreamableDelegate::CreateWeakLambda(__this, [__this]()
		{
			HandlePostLoadedStreamingGameFeatureData(__this);
		}),
		FStreamableManager::AsyncLoadHighPriority, TEXT("AFortGameModeAthena::PerformAsyncLoadForGameFeatureLootData"));
}

void FortGameModeAthena::AddGameFeature(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData)
{
	if (GameFeatureData && __this->bIsPlaylistDataLoaded)
	{
		PerformAsyncLoadForGameFeatureLootData(__this, GameFeatureData);
	}
}

void FortGameModeAthena::RemoveGameFeature(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData)
{

}

void FortGameModeAthena::UpdateLootForBuildingContainers(AFortGameModeAthena* __this)
{
	Originals::UpdateLootForBuildingContainers(__this);

	AFortGameStateAthena* GameStateAthena = Cast<AFortGameStateAthena>(__this->GameState);
	if (GameStateAthena && GameStateAthena->MapInfo)
	{
		FortAthenaMapInfo::UpdateBuildingContainerSpawns(GameStateAthena->MapInfo);
	}
}

void FortGameModeAthena::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5f90568, FinishWorldInitialization, Originals::FinishWorldInitialization);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x184, OnGivenMatchAssignment);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x113, ReadyToStartMatch_Implementation);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0xD8, SpawnDefaultPawnFor_Implementation);
	FMemoryLibrary::DetourHook(0x5FA67BC, StartNewSafeZonePhase, Originals::StartNewSafeZonePhase);
	FMemoryLibrary::DetourHook(0x5F8F684, FinishRestartPlayer, Originals::FinishRestartPlayer);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x19E, CreateAIDirector, Originals::CreateAIDirector);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x1BB, ApplyPlaylistLootTables);
	FMemoryLibrary::DetourHook(0x5FAACC8, UpdateLootForBuildingContainers, Originals::UpdateLootForBuildingContainers);
}