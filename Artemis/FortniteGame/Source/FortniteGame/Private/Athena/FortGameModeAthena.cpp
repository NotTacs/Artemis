#include "pch.h"
#include "../../Public/Athena/FortGameModeAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortInventoryOwnerInterface.h"
#include "FortniteGame\Source\FortniteGame\Public\FortLevelSaveComponent.h"
#include "../../Public/FortGameModeZone.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\AthenaAISettings.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\Systems\AthenaAIServicePlayerBots.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\AthenaAIPerceptionManager.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAISpawnerDataComponent_CosmeticLibrary.h"
#include "../../Public/Athena/FortAthenaMapInfo.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"

void FortGameModeAthena::FinishWorldInitialization(AFortGameModeAthena* __this, AFortWorldManager* WorldManager)
{
	printf(__FUNCTION__"\n");
	static void (*FortGameMode__FinishWorldInitialization)(AFortGameMode * __this, AFortWorldManager * WorldManager) = decltype(FortGameMode__FinishWorldInitialization)(AFortGameMode::GetDefaultObj()->VTable[0x15A]);
	FortLevelSaveComponent::RestoreFilteredPlaysetRecords();
	FortGameMode__FinishWorldInitialization(__this, WorldManager);
	FortGameModeZone::OnWorldFinishInitialization_PostLoad(__this);
	//FName DefaultPlaylistSolo = UKismetStringLibrary::Conv_StringToName(L"playlist_defaultsolo");
	//if (!__this->CurrentPlaylistName.IsValid())
	//{
	//	static void (*FortGameMode__SetCurrentPlaylistName)(AFortGameMode * __this, FName) = decltype(FortGameMode__SetCurrentPlaylistName)(__this->VTable[0x12E]);
	//	FortGameMode__SetCurrentPlaylistName(__this, DefaultPlaylistSolo);
	//}
	//TSharedPtr<FJsonObject> JsonObject = MakeShared<FJsonObject>();
	//OnGivenMatchAssignment(__this, true, JsonObject);

	printf("GameSession: %s\n", __this->GameSession->GetFullName().c_str());

	Originals::FinishWorldInitialization(__this, WorldManager);
}

void FortGameModeAthena::OnPlaylistDataLoaded(AFortGameModeAthena* __this)
{
	AFortGameStateAthena* GameStateAthena = Cast<AFortGameStateAthena>(__this->GameState);
	const UFortPlaylistAthena* CurrentPlaylistData = GameStateAthena ? GameStateAthena->GetCurrentPlaylistData() : nullptr;
	if (!CurrentPlaylistData)
	{
		return;
	}

	UE_LOG(LogFort, Log, TEXT("PLAYLIST: Playlist Object finished loading its assets and GameMode can now use the assets AFortGameModeAthena::OnPlaylistDataLoaded(), PlaylistName is %s (Server Only)"), *UKismetStringLibrary::Conv_NameToString(CurrentPlaylistData->PlaylistName));

	__this->bIsPlaylistDataLoaded = true;

	if (GameStateAthena->HasAuthority())
	{
		GameStateAthena->bAllowLayoutRequirementsFeature = CurrentPlaylistData->bAllowLayoutRequirementsFeature;
	}
	GameStateAthena->bIsLargeTeamGame = CurrentPlaylistData->bIsLargeTeamGame;
	GameStateAthena->FriendlyFireType = CurrentPlaylistData->FriendlyFireType;
	GameStateAthena->OverrideLootLevel(GameStateAthena->WorldLevel);

	if (CurrentPlaylistData->ForceKickAfterDeathMode != EForceKickAfterDeathMode::Disabled)
	{
		__this->ForceKickAfterDeathMode = CurrentPlaylistData->ForceKickAfterDeathMode;
		__this->ForceKickAfterDeathTime = CurrentPlaylistData->ForceKickAfterDeathTime;
	}
	__this->bRemoveFromSquadOnLogout = CurrentPlaylistData->bRemoveFromSquadOnLogout;

	GameStateAthena->ApplyPlaylistDataTables();

	GameStateAthena->SetupReplicatedRowEntriesForPlaylistData();

	__this->SafeZoneLocationBlacklistArray.Free();
	if (UCurveTable* SafeZoneLocationBlacklist = CurrentPlaylistData->SafeZoneLocationBlacklist.LoadSynchronus())
	{
		for (const auto& RowPair : SafeZoneLocationBlacklist->GetRowMap<FRealCurve>())
		{
			const FRealCurve* Curve = RowPair.Value();
			if (!Curve)
			{
				continue;
			}

			const float MinX = Curve->Eval(0.0f, 0.0f);
			const float MinY = Curve->Eval(1.0f, 0.0f);
			const float MaxX = Curve->Eval(2.0f, 0.0f);
			const float MaxY = Curve->Eval(3.0f, 0.0f);

			FVector4 BlacklistEntry;
			BlacklistEntry.X = FMath::Min(MaxX, MinX);
			BlacklistEntry.Y = FMath::Min(MaxY, MinY);
			BlacklistEntry.Z = FMath::Max(MaxX, MinX);
			BlacklistEntry.W = FMath::Max(MaxY, MinY);
			__this->SafeZoneLocationBlacklistArray.Add(BlacklistEntry);
		}
	}

	if (GameStateAthena->ActiveEventManager)
	{
		GameStateAthena->ActiveEventManager->ProcessActiveEventsForHotfixChanges();
	}

	if (AFortAthenaMapInfo* MapInfo = __this->SetUpGameStateMapInfoIfNeeded(GameStateAthena))
	{
		__this->InitializeSupplyDropList(CurrentPlaylistData, MapInfo);
		__this->InitializeBuildingGameplayActorList(CurrentPlaylistData, MapInfo);
		GameStateAthena->InitializeFromMapInfo();

		if (!__this->bFlightPathInitialized && MapInfo->IsMapInfoValidForAircraft())
		{
			MapInfo->InitializeFlightPath(GameStateAthena, false, 0.0f, 0.0f, 360.0f);
			__this->bFlightPathInitialized = true;
		}

		if (!__this->bSafeZoneLocationsInitialized)
		{
			__this->InitializeSafeZoneLocations();
		}
	}

	TSubclassOf<AFortTimeOfDayManager> TimeOfDayManagerClass = __this->GetPlaylistTimeOfDayManager();
	if (TimeOfDayManagerClass.Get() && TimeOfDayManagerClass.Get()->IsSubclassOf(AFortTimeOfDayManager::StaticClass()))
	{
		UWorld* World = __this->GetWorld();
		if (AFortWorldSettings* WorldSettings = World ? Cast<AFortWorldSettings>(World->K2_GetWorldSettings()) : nullptr)
		{
			WorldSettings->UpdateTimeOfDayManager();
		}
	}

	if (GameStateAthena->PoiManager)
	{
		GameStateAthena->PoiManager->InitializePoiManager();
	}

	__this->InitializeSpawnActorList(CurrentPlaylistData);

	__this->ExitCraftSpawnData.ExitCraftInfo = nullptr;
	if (UFortAthenaExitCraftInfo* ExitCraftInfo = CurrentPlaylistData->ExitCraftInfo.LoadSynchronus())
	{
		__this->ExitCraftSpawnData.ExitCraftInfo = ExitCraftInfo;
	}

	for (TActorIterator<ABuildingGameplayActorSpawnMachine> It(__this->GetWorld()); It; ++It)
	{
		(*It)->AthenaPostApplyPlaylistDataTables();
	}

	__this->InitializeStormCapSystem();
	__this->InitializeTeams();

	IConsoleManager* ConsoleManager = IConsoleManager::Get();
	IConsoleVariable* GCFrequencyVariable = ConsoleManager ? ConsoleManager->FindConsoleVariable(TEXT("gc.TimeBetweenPurgingPendingKillObjects")) : nullptr;
	if (GCFrequencyVariable)
	{
		const FString PlaylistNameString = UKismetStringLibrary::Conv_NameToString(CurrentPlaylistData->PlaylistName);

		bool bFoundGCSettingsOverride = false;
		for (const FGCSettingsOverride& GCSettingsOverride : __this->GCSettingsOverrideList)
		{
			if (GCSettingsOverride.PlaylistName != CurrentPlaylistData->PlaylistName)
			{
				continue;
			}

			if (__this->bDisableGCOnServerDuringMatch)
			{
				if (GCSettingsOverride.bEnableGCOnServerDuringMatch)
				{
					__this->bPlaylistHotfixChangedGCDisabling = true;
					__this->bDisableGCOnServerDuringMatch = false;
					UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being ENABLED during match by HOTFIX for Playlist: %s, bDisableGCOnServerDuringMatch is now set to FALSE!"), *PlaylistNameString);
				}
			}
			else if (!GCSettingsOverride.bEnableGCOnServerDuringMatch)
			{
				__this->bPlaylistHotfixChangedGCDisabling = true;
				__this->bDisableGCOnServerDuringMatch = true;
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being DISABLED during match by HOTFIX for Playlist: %s, bDisableGCOnServerDuringMatch is now set to TRUE!"), *PlaylistNameString);
			}

			if (GCSettingsOverride.GCFrequency > 0.0f)
			{
				__this->PlaylistHotfixOriginalGCFrequency = GCFrequencyVariable->GetFloat();
				GCFrequencyVariable->Set(GCSettingsOverride.GCFrequency, ECVF_SetByCode);
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being overridden by HOTFIX for Playlist: %s, and is setting it to %f"), *PlaylistNameString, GCSettingsOverride.GCFrequency);
			}
			else
			{
				UE_LOG(LogFort, Log, TEXT("PLAYLIST_HOTFIX: Garbage Collection is being overridden by HOTFIX for Playlist: %s, but is leaving frequency at DEFAULT of %f"), *PlaylistNameString, GCFrequencyVariable->GetFloat());
			}

			bFoundGCSettingsOverride = true;
		}

		if (!bFoundGCSettingsOverride)
		{
			if (CurrentPlaylistData->GarbageCollectionFrequency > 0.0f)
			{
				GCFrequencyVariable->Set(CurrentPlaylistData->GarbageCollectionFrequency, ECVF_SetByCode);
				UE_LOG(LogFort, Log, TEXT("PLAYLIST: Garbage Collection is being overridden by Playlist: %s, and is setting it to %f"), *PlaylistNameString, CurrentPlaylistData->GarbageCollectionFrequency);
			}
			else
			{
				UE_LOG(LogFort, Log, TEXT("PLAYLIST: Garbage Collection is being left alone by both Hotfix and Playlist: %s, it remains at %f"), *PlaylistNameString, GCFrequencyVariable->GetFloat());
			}
		}
	}

	if (GameStateAthena->AreAllAdditionalPlaylistLevelsVisible())
	{
		__this->HandleAllPlaylistLevelsVisible();
	}
	else
	{
		GameStateAthena->OnAllAdditionalPlaylistLevelsVisibleDelegate.Add(FSimpleDelegate::CreateWeakLambda(__this, [__this]()
		{
			__this->HandleAllPlaylistLevelsVisible();
		}));
	}

	AFortGameModeZone::NotifyGameIsReadyToSelectLoot().Broadcast();
	AFortGameModeAthena::NotifyPlaylistDataLoaded().Broadcast(__this);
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
	printf(__FUNCTION__"\n");
	static void (*FortGameMode__OnGivenMatchAssignment)(AFortGameModeAthena * __this, bool bSuccess, TSharedPtr<FJsonObject>& MatchOptions) = decltype(FortGameMode__OnGivenMatchAssignment)(AFortGameMode::GetDefaultObj()->VTable[0x184]);
	FortGameMode__OnGivenMatchAssignment(__this, bSuccess, MatchOptions);

	AFortGameSession* FortGameSession = Cast<AFortGameSession>(__this->GameSession);
	if (bSuccess && FortGameSession && FortGameSession->BeaconHostListener)
	{
		FortGameSession->BeaconHostListener->PauseBeaconRequests(false);
	}

	for (const auto& [Key, Value] : MatchOptions->Values)
	{
		if (!Value.IsValid())
		{
			continue;
		}

		switch (Value->Type)
		{
		case EJson::String:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: String | Value: %s"), *Key, *Value->AsString());
			break;

		case EJson::Number:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: Number | Value: %f"), *Key, Value->AsNumber());
			break;

		case EJson::Boolean:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: Boolean | Value: %s"), *Key, Value->AsBool() ? TEXT("True") : TEXT("False"));
			break;

		case EJson::Object:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: Object"), *Key);
			break;

		case EJson::Array:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: Array"), *Key);
			break;

		case EJson::Null:
		case EJson::None:
			UE_LOG(LogTemp, Log, TEXT("Key: %s | Type: Null/None"), *Key);
			break;
		}
	}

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

		__this->WarmupRequiredPlayerCount = 1;

		if (Playlist->AISettings)
		{
			OverrideAISettings(__this, Playlist->AISettings);
		}

		if (!__this->AIGoalManager)
		{
			__this->CreateAIGoalManager();
		}

		if (!__this->SpawningPolicyManager)
		{
			__this->SpawningPolicyManager = UWorld::GetWorld()->SpawnActor<AFortAthenaSpawningPolicyManager>();
			__this->SpawningPolicyManager->GameModeAthena = __this;
			__this->SpawningPolicyManager->GameStateAthena = GameState;
		}

		if (__this->AISettings)
		{
			__this->AISettings->AIServices[1] = UAthenaAIServicePlayerBots::StaticClass();
		}

		UE_LOG(LogArtemis, Log, TEXT("AFortGameModeAthena::OnGivenMatchAssignment Initialied Playlist to %s"), *Playlist->GetName());

		static TArray<FName> BlacklistedNames;
		if (UFortGameInstance* GameInstance = Cast<UFortGameInstance>(UWorld::GetWorld()->OwningGameInstance))
		{
			for (const FString& BlacklistedCosmetic : GameInstance->CosmeticsBlacklistedByHotfix)
			{
				BlacklistedNames.Add(UKismetStringLibrary::Conv_StringToName(BlacklistedCosmetic));
			}
		}

		auto LoadCosmetics = [](const TCHAR* AssetType, TArray<UAthenaCosmeticItemDefinition*>& OutCosmetics)
		{
			FPrimaryAssetType PrimaryAssetType{};
			PrimaryAssetType.Name = UKismetStringLibrary::Conv_StringToName(AssetType);

			TArray<FPrimaryAssetId> AssetIds;
			UKismetSystemLibrary::GetPrimaryAssetIdList(PrimaryAssetType, &AssetIds);
			const int32 NumAssets = AssetIds.Num();

			TArray<TSoftObjectPtr<UObject>> PickedCosmetics;
			TArray<FSoftObjectPath> PathsToLoad;
			while (AssetIds.Num() > 0)
			{
				const int32 AssetIndex = FMath::RandRange(0, AssetIds.Num() - 1);
				const FPrimaryAssetId AssetId = AssetIds[AssetIndex];
				AssetIds.RemoveAtSwap(AssetIndex, 1, false);

				const std::string AssetName = AssetId.PrimaryAssetName.ToString();
				if (AssetName.find("_TBD_") != std::string::npos || AssetName.find("_NPC_") != std::string::npos || BlacklistedNames.Contains(AssetId.PrimaryAssetName))
				{
					continue;
				}

				const TSoftObjectPtr<UObject> Cosmetic = UKismetSystemLibrary::GetSoftObjectReferenceFromPrimaryAssetId(AssetId);
				if (!Cosmetic.IsNull())
				{
					PickedCosmetics.Add(Cosmetic);
					PathsToLoad.Add(Cosmetic.ToSoftObjectPath());
				}
			}

			if (PathsToLoad.Num() > 0)
			{
				UFortAssetManager::Get()->GetStreamableManager().RequestSyncLoad(PathsToLoad);
			}

			for (const TSoftObjectPtr<UObject>& PickedCosmetic : PickedCosmetics)
			{
				UAthenaCosmeticItemDefinition* Cosmetic = Cast<UAthenaCosmeticItemDefinition>(PickedCosmetic.LoadSynchronus());
				const std::string DisplayName = Cosmetic ? UKismetTextLibrary::Conv_TextToString(Cosmetic->DisplayName).ToString() : "";
				if (!DisplayName.empty() && DisplayName != "TBD")
				{
					OutCosmetics.Add(Cosmetic);
				}
			}
		};

		LoadCosmetics(TEXT("AthenaCharacter"), __this->CharacterCosmetics);

		TArray<FSoftObjectPath> CharacterPartPaths;
		for (UAthenaCosmeticItemDefinition* Cosmetic : __this->CharacterCosmetics)
		{
			if (const UAthenaCharacterItemDefinition* Character = Cast<UAthenaCharacterItemDefinition>(Cosmetic))
			{
				for (const TSoftObjectPtr<UCustomCharacterPart>& CharacterPart : Character->BaseCharacterParts)
				{
					CharacterPartPaths.Add(CharacterPart.ToSoftObjectPath());
				}
			}
		}

		if (CharacterPartPaths.Num() > 0)
		{
			UFortAssetManager::Get()->GetStreamableManager().RequestSyncLoad(CharacterPartPaths);
		}

		const int32 NumCharacters = __this->CharacterCosmetics.Num();
		for (int32 CharacterIndex = __this->CharacterCosmetics.Num() - 1; CharacterIndex >= 0; --CharacterIndex)
		{
			const UAthenaCharacterItemDefinition* Character = Cast<UAthenaCharacterItemDefinition>(__this->CharacterCosmetics[CharacterIndex]);
			bool bHasBody = false;
			if (Character)
			{
				for (const TSoftObjectPtr<UCustomCharacterPart>& CharacterPart : Character->BaseCharacterParts)
				{
					const UCustomCharacterPart* LoadedCharacterPart = CharacterPart.Get();
					if (LoadedCharacterPart && LoadedCharacterPart->CharacterPartType == EFortCustomPartType::Body && !LoadedCharacterPart->SkeletalMesh.IsNull())
					{
						bHasBody = true;
						break;
					}
				}
			}

			if (!bHasBody)
			{
				__this->CharacterCosmetics.RemoveAt(CharacterIndex);
			}
		}

		LoadCosmetics(TEXT("AthenaBackpack"), __this->BackpackCosmetics);
		LoadCosmetics(TEXT("AthenaPickaxe"), __this->PickaxeCosmetics);
		LoadCosmetics(TEXT("AthenaGlider"), __this->GliderCosmetics);
		LoadCosmetics(TEXT("AthenaSkyDiveContrail"), __this->SkyDiveContrailCosmetics);
		LoadCosmetics(TEXT("AthenaHat"), __this->HatCosmetics);
		LoadCosmetics(TEXT("AthenaDance"), __this->DanceCosmetics);
		LoadCosmetics(TEXT("AthenaVictoryPose"), __this->VictoryPoseCosmetics);
		LoadCosmetics(TEXT("AthenaMapMarker"), __this->MapMarkerCosmetics);
		LoadCosmetics(TEXT("AthenaConsumableEmote"), __this->ConsumableEmoteCosmetics);
		LoadCosmetics(TEXT("AthenaLoadingScreen"), __this->LoadingScreenCosmetics);
		LoadCosmetics(TEXT("AthenaBattleBus"), __this->BattleBusCosmetics);

		TArray<UObject*> Playsets = UFortKismetLibrary::JonLHack_GetAllObjectsOfClassFromPath(L"/Game/Playsets/", UFortPlaysetItemDefinition::StaticClass());
		for (auto& Playset : Playsets)
		{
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
}

TSubclassOf<AGameSession>* FortGameModeAthena::GetGameSessionClass(AFortGameModeAthena* __this, TSubclassOf<AGameSession>* OutClass)
{
	*OutClass = AFortGameSessionDedicatedAthena::StaticClass();
	return OutClass;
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
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x1BA, OnPlaylistDataLoaded);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x113, ReadyToStartMatch_Implementation);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0xD8, SpawnDefaultPawnFor_Implementation);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0xE3, GetGameSessionClass);
	FMemoryLibrary::DetourHook(0x5FA67BC, StartNewSafeZonePhase, Originals::StartNewSafeZonePhase);
	FMemoryLibrary::DetourHook(0x5F8F684, FinishRestartPlayer, Originals::FinishRestartPlayer);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x19E, CreateAIDirector, Originals::CreateAIDirector);
	FMemoryLibrary::VFTHook(AFortGameModeAthena::GetDefaultObj()->VTable, 0x1BB, ApplyPlaylistLootTables);
	FMemoryLibrary::DetourHook(0x5FAACC8, UpdateLootForBuildingContainers, Originals::UpdateLootForBuildingContainers);
}