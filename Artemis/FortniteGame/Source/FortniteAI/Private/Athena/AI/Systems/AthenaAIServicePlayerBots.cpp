#include "pch.h"
#include "../../../../Public/Athena/AI/Systems/AthenaAIServicePlayerBots.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Backend/Public/Backend.h"
#include "Engine/Source/Runtime/Core/Public/HAL/IConsoleManager.h"

int32 PlayerBotsConsoleVariables::BotMaxSpawnAmount = *reinterpret_cast<int32*>(InSDKUtils::GetImageBase() + 0xB1BE974);

int32 AthenaAIServicePlayerBots::GetPlaylistMaxPlayerCount(UAthenaAIServicePlayerBots* __this)
{
	if (!__this->CachedGameState)
	{
		UE_LOG(LogAthenaAIServicePlayerBots, Error, TEXT("UAthenaAIServicePlayerBots::GetPlaylistMaxPlayerCount: No game state cached, failed to get max player count"));
		return 0;
	}
	UFortPlaylistAthena* CurrentPlaylistData = __this->CachedGameState->CurrentPlaylistInfo.BasePlaylist;
	if (!CurrentPlaylistData)
	{
		UE_LOG(LogAthenaAIServicePlayerBots, Error, TEXT("UAthenaAIServicePlayerBots::GetPlaylistMaxPlayerCount: No playlist data recieved from game state, failed to get max player count"));
		return 0;
	}
	if (CurrentPlaylistData->bOverrideMaxPlayers && CurrentPlaylistData->MaxHumanAndBotParticipants > 0)
	{
		return CurrentPlaylistData->MaxHumanAndBotParticipants;
	}
	else
	{
		return CurrentPlaylistData->MaxPlayers;
	}
}

void AthenaAIServicePlayerBots::CalculateSpawnAmountAndSkill(UAthenaAIServicePlayerBots* __this)
{
	if (!__this->bSpawningAmountComputed)
	{
		int32 MMRBracketLow = __this->CachedMMRSpawningInfo.MMRBracketLow;
		if (MMRBracketLow > -99999
			&& MMRBracketLow < __this->CachedMMRSpawningInfo.MMRBracketHigh
			&& __this->CachedMMRSpawningInfo.SpawningInfos.Num() > 0
			&& __this->CachedMMRSpawningInfo.TotalSpawningInfoWeight > 0)
		{
			if (__this->CachedAmountOfBotsToSpawn == -1)
			{
				int32 OverridenMaxSpawnCount = __this->OverridenMaxSpawnAmount;
				if (OverridenMaxSpawnCount == -1)
				{
					if (__this->CachedGameMode)
					{
						int32 NumBotsToSpawn = -1; /*HMU IF YOU CAN FIND AFortGameModeAthena::NumBotsToSpawn, but I'm pretty sure this is always gonna be 0*/
						int32 MaxPlayerCount = AthenaAIServicePlayerBots::GetPlaylistMaxPlayerCount(__this);
						if (NumBotsToSpawn < 0 || NumBotsToSpawn >= MaxPlayerCount)
						{
							NumBotsToSpawn = 0;
							if (int32 CalculatedBotSpawnAmount = MaxPlayerCount - __this->CachedHumanPlayersCount)
								NumBotsToSpawn = CalculatedBotSpawnAmount;
						}

						OverridenMaxSpawnCount = NumBotsToSpawn;

						if (PlayerBotsConsoleVariables::BotMaxSpawnAmount > 0 && OverridenMaxSpawnCount > PlayerBotsConsoleVariables::BotMaxSpawnAmount)
						{
							OverridenMaxSpawnCount = PlayerBotsConsoleVariables::BotMaxSpawnAmount;
						}
					}
				}
				__this->CachedAmountOfBotsToSpawn = OverridenMaxSpawnCount;
			}

			__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed = 0;
			for (FMMRSpawningInfo& SpawningInfo : __this->CachedMMRSpawningInfo.SpawningInfos)
			{
				const float Weight = (__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight > 0) ?
					SpawningInfo.BotSpawningDataInfoWeight / static_cast<float>(__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight) : 0.0f;
				const int32 AmountToSpawn = static_cast<int32>(static_cast<float>(__this->CachedAmountOfBotsToSpawn) * Weight);
				SpawningInfo.NumBotsToSpawn = AmountToSpawn;

				/*TODO: Add ensure*/
				// ensure(AmountToSpawn >= 0)
				__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed += AmountToSpawn;
			}

			if (__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed < __this->CachedAmountOfBotsToSpawn)
			{
				for (FMMRSpawningInfo& SpawningInfo : __this->CachedMMRSpawningInfo.SpawningInfos)
				{
					SpawningInfo.NumBotsToSpawn++;

					if (++__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed >= __this->CachedAmountOfBotsToSpawn)
					{
						break;
					}
				}
			}

			if (__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed != __this->CachedAmountOfBotsToSpawn)
			{
				__this->CachedMMRSpawningInfo.CachedTotalAmountToSpawnComputed = 0;
				UE_LOG(LogAthenaAIServicePlayerBots, Error, TEXT("Was not able to compute the right number of player bots to spawn matching the proper MMR requested."));
			}

			__this->bSpawningAmountComputed = true;
		}
		else
		{
			UE_LOG(LogAthenaAIServicePlayerBots, Error,
				TEXT("Phoebe:UpdateSpawningInfos: Can't update spawning infos as MMR bracket is not valid!"));
		}
	}
}

void AthenaAIServicePlayerBots::UseFailSafeMMRInfo(UAthenaAIServicePlayerBots* __this, float SkillOverride)
{
	__this->CachedMMRSpawningInfo.MMRBracketLow = -1000;
	__this->CachedMMRSpawningInfo.MMRBracketHigh = 4000;
	__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight = 100;
	__this->CachedMMRSpawningInfo.SpawningInfos.Free();

	FMMRSpawningInfo SpawningItem{};
	SpawningItem.BotSpawningDataInfoWeight = 100.f;
	SpawningItem.BotSpawningDataInfoTargetELO = (SkillOverride > -1.0f) ? SkillOverride: 1100.0f;
	SpawningItem.NumBotsToSpawn = 0;
	SpawningItem.AISpawnerData = __this->DefaultBotAISpawnerData.Get();
	__this->CachedMMRSpawningInfo.SpawningInfos.Add(SpawningItem);
	AthenaAIServicePlayerBots::CalculateSpawnAmountAndSkill(__this);
}

void AthenaAIServicePlayerBots::InitializeMMRInfos(UAthenaAIServicePlayerBots* __this)
{
	if (__this->GetWorld())
	{
		AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(__this->GetWorld()->GameState);
		if (GameState)
		{
			int32 AverageMMR = 2200; /*TODO: HOOK GetAvgPlayerMMR*/
			const UFortPlaylistAthena* Playlist = GameState->CurrentPlaylistInfo.BasePlaylist;
			const bool bPlaylistDoesNotSupportSBMM = (AverageMMR == 0) && Playlist && !Playlist->bUsePlayerRating;

			if (bPlaylistDoesNotSupportSBMM)
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Warning, TEXT("Phoebe:InitializeMMRInfos: fallback to failsafe MMR Spawning info, reason: %s, MMR: %d"),
					bPlaylistDoesNotSupportSBMM ? TEXT("Playlist does not support SBMM") : TEXT("MMR is Invalid"), AverageMMR);

				UseFailSafeMMRInfo(__this, -1.0f);
				return;
			}

			__this->MMRSpawnTable.ObjectID.AssetPathName = UKismetStringLibrary::Conv_StringToName(L"/Game/Athena/AI/Phoebe/PhoebeSpawningTables/PhoebeMMRSpawning.PhoebeMMRSpawning");
			UDataTable* MMRSpawnSpecTable = __this->StaticLoadObject<UDataTable>(UKismetStringLibrary::Conv_NameToString(__this->MMRSpawnTable.ObjectID.AssetPathName).ToString());
			if (!MMRSpawnSpecTable)
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Error,
					TEXT("Phoebe:InitializeMMRInfos: Invalid Game average MMR: %d!, fallback to failsafe MMR spawning info"),
					AverageMMR);

				UseFailSafeMMRInfo(__this, -1.0f);
				return;
			}

			MMRSpawnSpecTable->AddToRoot();

			const FMMRSpawningBracketBotDataTableRow* FoundRow = nullptr;
			for (const TPair<FName, uint8*>& RowPair : MMRSpawnSpecTable->RowMap)
			{
				const FMMRSpawningBracketBotDataTableRow* Row = reinterpret_cast<const FMMRSpawningBracketBotDataTableRow*>(RowPair.Value());

				const bool bValidBracket = Row->MMRBracketLow > -99999
					&& Row->MMRBracketLow < Row->MMRBracketHigh;

				if (bValidBracket && AverageMMR >= Row->MMRBracketLow && AverageMMR <= Row->MMRBracketHigh)
				{
					FoundRow = Row;
					break;
				}
			}

			if (!FoundRow)
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Error,
					TEXT("Phoebe:InitializeMMRInfos: Invalid Average MMR (can't retrieve Table Entry) Bracket: %d, %d !, fallback to failsafe MMR spawning info"),
					__this->CachedMMRSpawningInfo.MMRBracketLow, __this->CachedMMRSpawningInfo.MMRBracketHigh);

				UseFailSafeMMRInfo(__this, -1.0f);
				return;
			}

			UE_LOG(LogFort, Display, TEXT("Phoebe:InitializeMMRInfos: Average MMR used : %d!"), AverageMMR);

			__this->CachedMMRSpawningInfo.MMRBracketLow = FoundRow->MMRBracketLow;
			__this->CachedMMRSpawningInfo.MMRBracketHigh = FoundRow->MMRBracketHigh;

			if (__this->CachedMMRSpawningInfo.MMRBracketLow <= -99999
				|| __this->CachedMMRSpawningInfo.MMRBracketLow >= __this->CachedMMRSpawningInfo.MMRBracketHigh
				|| FoundRow->PhaseSpawningItems.Num() == 0)
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Error,
					TEXT("Phoebe:InitializeMMRInfos: Invalid Average MMR Bracket: %d, %d !, fallback to failsafe MMR spawning info"),
					__this->CachedMMRSpawningInfo.MMRBracketLow, __this->CachedMMRSpawningInfo.MMRBracketHigh);

				UseFailSafeMMRInfo(__this, -1.0f);
				return;
			}

			UE_LOG(LogFort, Display, TEXT("Phoebe:InitializeMMRInfos: MMR Bracket used: %d, %d !"),
				__this->CachedMMRSpawningInfo.MMRBracketLow, __this->CachedMMRSpawningInfo.MMRBracketHigh);

			__this->CachedMMRSpawningInfo.SpawningInfos.Free();
			__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight = 0;

			const FMMRPhaseSpawningDataTableInfo& FirstPhase = FoundRow->PhaseSpawningItems[0];

			for (FMMRSpawningDataTableInfo& SpawningItem : FirstPhase.SpawningItems)
			{
				FMMRSpawningInfo SpawnInfo{};
				SpawnInfo.AISpawnerData = SpawningItem.AISpawnerData;
				SpawningItem.AISpawnerData.Get()->AddToRoot();
				SpawnInfo.BotSpawningDataInfoTargetELO = SpawningItem.Skill;
				SpawnInfo.BotSpawningDataInfoWeight = SpawningItem.Weight;

				__this->CachedMMRSpawningInfo.SpawningInfos.Add(SpawnInfo);

				__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight = static_cast<int32>(static_cast<float>(__this->CachedMMRSpawningInfo.TotalSpawningInfoWeight) + SpawningItem.Weight);
			}

			if (__this->CachedMMRSpawningInfo.MMRBracketLow <= -99999
				|| __this->CachedMMRSpawningInfo.MMRBracketLow >= __this->CachedMMRSpawningInfo.MMRBracketHigh
				|| __this->CachedMMRSpawningInfo.SpawningInfos.Num() <= 0)
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Error,
					TEXT("Phoebe:InitializeMMRInfos: Invalid ELO Spawn infos for MMR bracket %d, %d !, fallback to failsafe MMR spawning info"),
					__this->CachedMMRSpawningInfo.MMRBracketLow, __this->CachedMMRSpawningInfo.MMRBracketHigh);

				UseFailSafeMMRInfo(__this, -1.0f);
				return;
			}

			CalculateSpawnAmountAndSkill(__this);
		}
	}
}

void AthenaAIServicePlayerBots::WaitForMatchAssignmentReady(UAthenaAIServicePlayerBots* __this, FFlowHandleSharedPtr* FlowHandle)
{
	if (!BackendVars::PlayerBots::bHumanPlayersCountReceived.load(std::memory_order_acquire))
	{
		if (PendingMatchAssignmentService)
		{
			UE_LOG(LogAthenaAIServicePlayerBots, Error, TEXT("WaitForMatchAssignmentReady: Already waiting on the backend, letting the original handle this call"));
			return Originals::WaitForMatchAssignmentReady(__this, FlowHandle);
		}

		UE_LOG(LogAthenaAIServicePlayerBots, Log, TEXT("WaitForMatchAssignmentReady: Waiting for the backend to send the human player count..."));

		PendingMatchAssignmentService = __this;
		PendingMatchAssignmentFlowHandle = *FlowHandle;
		*FlowHandle = {};
		return;
	}

	__this->CachedHumanPlayersCount = BackendVars::PlayerBots::CachedHumanPlayersCount.load(std::memory_order_relaxed);

	UE_LOG(LogAthenaAIServicePlayerBots, Log, TEXT("WaitForMatchAssignmentReady: CachedHumanPlayersCount = %d"), __this->CachedHumanPlayersCount);

	return Originals::WaitForMatchAssignmentReady(__this, FlowHandle);
}

void AthenaAIServicePlayerBots::TickPendingMatchAssignment()
{
	if (!PendingMatchAssignmentService || !BackendVars::PlayerBots::bHumanPlayersCountReceived.load(std::memory_order_acquire))
	{
		return;
	}

	UAthenaAIServicePlayerBots* Service = PendingMatchAssignmentService;
	FFlowHandleSharedPtr FlowHandle = PendingMatchAssignmentFlowHandle;
	PendingMatchAssignmentService = nullptr;
	PendingMatchAssignmentFlowHandle = {};

	WaitForMatchAssignmentReady(Service, &FlowHandle);
}

void AthenaAIServicePlayerBots::PlacePlayerBotsInAircraft(UAthenaAIServicePlayerBots* __this, const TArray<AFortAthenaAircraft*> Aircrafts)
{
	if (__this->CachedAIPopulationTracker)
	{
		for (FFortServerBotInfo& BotInfo : __this->PlayerBots)
		{
			if (BotInfo.BotController)
			{
				AFortAthenaAircraft* Aircraft = Cast<AFortGameStateAthena>(UWorld::GetWorld()->GameState)->Aircrafts[0];
				BotInfo.BotController->EnterAircraft(Aircraft);
			}
		}

		int32 OverrideSquadCount = UFortScalableFloatUtils::GetValueAsInteger(__this->OverridePOISpreadingSquadCount, 0);
		if (OverrideSquadCount < 0)
		{
			float Ratio = UFortScalableFloatUtils::GetValue(__this->UseAllBattleBusPOIsSquadRatio);
			//STUFF HERE
		}
		else
		{
			//STUFF HERRE
		}

		return;
	}

	UE_LOG(LogAthenaAIServicePlayerBots, Error, TEXT("[UAthenaAIServicePlayerBots::PlacePlayerBotsInAircraft] No CachedAIPopulationTracker present!"));
}

void AthenaAIServicePlayerBots::OnPlayerBotSpawned(UAthenaAIServicePlayerBots* __this, AActor* Actor, const int SpawnRequestID, double PawnMMR)
{
	UE_LOG(LogAthenaAIServicePlayerBots, Log, L"OnPlayerBotSpawned.");
	AthenaAIServicePlayerBots::Originals::OnPlayerBotSpawned(__this, Actor, SpawnRequestID, PawnMMR);
	AFortPlayerPawnAthena* FortPlayerPawn = Cast<AFortPlayerPawnAthena>(Actor);
	if (FortPlayerPawn)
	{
		AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(FortPlayerPawn->PlayerState);
		static __int64(*FindOrAdd)(__int64, int) = decltype(FindOrAdd)(InSDKUtils::GetImageBase() + 0x12E76A0);
		static __int64(*PlayerlistAdd)(__int64, __int64) = decltype(PlayerlistAdd)(InSDKUtils::GetImageBase() + 0x12E7338);

		__int64 TeamIdxPlayerList = FindOrAdd(__int64(UWorld::GetWorld()->GameState) + 0x1678, PlayerState->TeamIndex);
		PlayerlistAdd(TeamIdxPlayerList, __int64(PlayerState));
		__int64 SquadIdPlayerList = FindOrAdd(__int64(UWorld::GetWorld()->GameState) + 0x16B0, PlayerState->SquadId);
		PlayerlistAdd(SquadIdPlayerList, __int64(PlayerState));
	}
}

void AthenaAIServicePlayerBots::OnStart(UAthenaAIServicePlayerBots* __this)
{
	static const TArray<TPair<const TCHAR*, const TCHAR*>> NamedPOIs =
	{
		{ TEXT("Phoebe.POI.CampCuddles.IsEnabled"), TEXT("Athena.Location.POI.CampCuddles")},
		{ TEXT("Phoebe.POI.ChonkersSpeedway.IsEnabled"), TEXT("Athena.Location.POI.ChonkersSpeedway") },
		{ TEXT("Phoebe.POI.CondoCanyon.IsEnabled"), TEXT("Athena.Location.POI.CondoCanyon") },
		{ TEXT("Phoebe.POI.CreamyCrossroads.IsEnabled"), TEXT("Athena.Location.POI.CreamyCrossroads") },
		{ TEXT("Phoebe.POI.DailyBugle.IsEnabled"), TEXT("Athena.Location.POI.DailyBugle") },
		{ TEXT("Phoebe.POI.GreasyGrove.IsEnabled"), TEXT("Athena.Location.POI.GreasyGrove") },
		{ TEXT("Phoebe.POI.LogJam.IsEnabled"), TEXT("Athena.Location.POI.LogJam") },
		{ TEXT("Phoebe.POI.Sanctuary.IsEnabled"), TEXT("Athena.Location.POI.Sanctuary") },
		{ TEXT("Phoebe.POI.SleepySound.IsEnabled"), TEXT("Athena.Location.POI.SleepySound") },
		{ TEXT("Phoebe.POI.TiltedTowers.IsEnabled"), TEXT("Athena.Location.POI.TiltedTowers") },
		{ TEXT("Phoebe.POI.TheJoneses.IsEnabled"), TEXT("Athena.Location.POI.TheJoneses") },
	};

	static const TArray<TPair<const TCHAR*, const TCHAR*>> UnnamedPOIs =
	{
		{ TEXT("Phoebe.POI.BlockHouse.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.BlockHouse") },
		{ TEXT("Phoebe.POI.BoatClub.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.BoatClub") },
		{ TEXT("Phoebe.POI.BuriedDesertTown.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.BuriedDesertTown") },
		{ TEXT("Phoebe.POI.ButterBarn.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.ButterBarn") },
		{ TEXT("Phoebe.POI.CrackshotCabin.IsEnabled"), TEXT("Athena.Location.UnnamedPOI.CrackshotsCabin") },
		{ TEXT("Phoebe.POI.CrazyCactus.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.CrazyCactus") },
		{ TEXT("Phoebe.POI.FancyMansion.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.FancyMansion") },
		{ TEXT("Phoebe.POI.FishingShacks.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.FishingShacks") },
		{ TEXT("Phoebe.POI.LoggingDock.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.LoggingDock") },
		{ TEXT("Phoebe.POI.PlantNursery.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.PlantNursery") },
		{ TEXT("Phoebe.POI.RockyReels.IsEnabled"), TEXT("Athena.Location.POI.RockyReels") },
		{ TEXT("Phoebe.POI.RuinedTempleJungle.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.RuinedTempleJungle") },
		{ TEXT("Phoebe.POI.RuinedTempleTropical.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.RuinedTempleTropical") },
		{ TEXT("Phoebe.POI.SevenRocketBase.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.Seven.RocketBase") },
		{ TEXT("Phoebe.POI.ShiftyShafts.IsEnabled"), TEXT("Athena.Location.POI.ShiftyShafts") },
		{ TEXT("Phoebe.POI.SunnyStepRuins.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.SunnyStepRuin") },
		{ TEXT("Phoebe.POI.VolcanoMonitoringStation.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.VolcanoMonitoringStation") },
		{ TEXT("Phoebe.POI.WindPowerBuilding.IsEnabled"), TEXT("Athena.Location.UnNamedPOI.WindPowerBuilding") },
	};

	UCurveTable* ManagerData = UObject::StaticLoadObject<UCurveTable>("/Game/Athena/AI/Phoebe/ManagerData/Phoebe_ManagerData.Phoebe_ManagerData");

	if (__this->BattleBusTagQueryPOIList.Num() == 0)
	{
		for (const TPair<const TCHAR*, const TCHAR*>& QueryInfo : NamedPOIs)
		{
			const FGameplayTag LocationTag = FGameplayTag::RequestGameplayTag(FName(QueryInfo.Value(), EFindName::FNAME_Add), false);
			if (!LocationTag.IsValid())
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Warning, TEXT("UAthenaAIServicePlayerBots:OnStart: tag %s does not exist"), QueryInfo.Value());
				continue;
			}

			FBattleBusPOI POI{};
			POI.IsEnabled.Value = 1.0f;
			POI.IsEnabled.LocalCachedCurveID = INDEX_NONE;
			POI.IsEnabled.Curve.CurveTable = ManagerData;
			POI.IsEnabled.Curve.RowName = FName(QueryInfo.Key(), EFindName::FNAME_Add);
			POI.POIFilterQuery.TagDictionary.Add(LocationTag);
			for (const uint8 Token : { 0, 1, 1, 1, 0 })
			{
				POI.POIFilterQuery.QueryTokenStream.Add(Token);
			}
			__this->BattleBusTagQueryPOIList.Add(POI);
		}
	}

	if (__this->SecondaryBattleBusTagQueryPOIList.Num() == 0)
	{
		for (const TPair<const TCHAR*, const TCHAR*>& QueryInfo : UnnamedPOIs)
		{
			const FGameplayTag LocationTag = FGameplayTag::RequestGameplayTag(FName(QueryInfo.Value(), EFindName::FNAME_Add), false);
			if (!LocationTag.IsValid())
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Warning, TEXT("UAthenaAIServicePlayerBots:OnStart: tag %s does not exist"), QueryInfo.Value());
				continue;
			}

			FBattleBusPOI POI{};
			POI.IsEnabled.Value = 1.0f;
			POI.IsEnabled.LocalCachedCurveID = INDEX_NONE;
			POI.IsEnabled.Curve.CurveTable = ManagerData;
			POI.IsEnabled.Curve.RowName = FName(QueryInfo.Key(), EFindName::FNAME_Add);
			POI.POIFilterQuery.TagDictionary.Add(LocationTag);
			for (const uint8 Token : { 0, 1, 1, 1, 0 })
			{
				POI.POIFilterQuery.QueryTokenStream.Add(Token);
			}
			__this->SecondaryBattleBusTagQueryPOIList.Add(POI);
		}
	}

	if (__this->OnGroundTagQueryPOIList.Num() == 0)
	{
		for (const TPair<const TCHAR*, const TCHAR*>& QueryInfo : NamedPOIs)
		{
			const FGameplayTag LocationTag = FGameplayTag::RequestGameplayTag(FName(QueryInfo.Value(), EFindName::FNAME_Add), false);
			if (!LocationTag.IsValid())
			{
				UE_LOG(LogAthenaAIServicePlayerBots, Warning, TEXT("UAthenaAIServicePlayerBots:OnStart: tag %s does not exist"), QueryInfo.Value());
				continue;
			}

			FNavigationPOI POI{};
			POI.IsEnabled.Value = 1.0f;
			POI.IsEnabled.LocalCachedCurveID = INDEX_NONE;
			POI.IsEnabled.Curve.CurveTable = ManagerData;
			POI.IsEnabled.Curve.RowName = FName(QueryInfo.Key(), EFindName::FNAME_Add);
			POI.POIFilterQuery.TagDictionary.Add(LocationTag);
			for (const uint8 Token : { 0, 1, 1, 1, 0 })
			{
				POI.POIFilterQuery.QueryTokenStream.Add(Token);
			}
			__this->OnGroundTagQueryPOIList.Add(POI);
		}
	}

	if (!__this->TagQueryWeightChance)
	{
		__this->TagQueryWeightChance = UObject::StaticLoadObject<UCurveFloat>("/Game/Athena/AI/Phoebe/FloatTables/Phoebe_SelectPOIToJumpChanceByDistance.Phoebe_SelectPOIToJumpChanceByDistance");
	}

	if (__this->FindLocationsAroundPOIQuery.IsNull())
	{
		__this->FindLocationsAroundPOIQuery.ObjectID.AssetPathName = FName(TEXT("/Game/Athena/AI/Phoebe/EQS/EQS_Phoebe_FindLocationInPOI.EQS_Phoebe_FindLocationInPOI"), EFindName::FNAME_Add);
	}

	__this->bDoMapSampling = true;
	__this->EQSMapSampling.ObjectID.AssetPathName = FName(TEXT("/Game/Athena/AI/Phoebe/EQS/EQS_Phoebe_BaseNavigation.EQS_Phoebe_BaseNavigation"), EFindName::FNAME_Add);

	__this->BotItemDataTable = UObject::StaticLoadObject<UDataTable>("Game/Athena/AI/Phoebe/ManagerData/PhoebeItemData.PhoebeItemData");

	__this->GamePhaseToStartSpawning = EAthenaGamePhase::Warmup;

	__this->DebugMinimapData.DebugMinimapIconBrush.ResourceObject = UObject::StaticLoadObject<UTexture2D>("/Game/Athena/HUD/Spectator/DeimosRiftMapIcon.DeimosRiftMapIcon");
	__this->DebugMinimapData.DebugMinimapIconBrush.ImageSize = FVector2D(36, 36);
	__this->DebugMinimapData.DebugMinimapIconScale = FVector2D(0.5, 0.5);

	__this->UseAllBattleBusPOIsSquadRatio.Value = 1.0f;
	__this->UseAllBattleBusPOIsSquadRatio.Curve.CurveTable = UObject::StaticLoadObject<UCurveTable>("/Game/Athena/AI/Phoebe/ManagerData/Phoebe_ManagerData.Phoebe_ManagerData");
	__this->UseAllBattleBusPOIsSquadRatio.Curve.RowName = UKismetStringLibrary::Conv_StringToName(L"Phoebe.UseAllBattleBusPOIsSquadRatio");

	if (IConsoleVariable* BotMinimapVariable = IConsoleManager::Get()->FindConsoleVariable(TEXT("Phoebe.Minimap")))
	{
		BotMinimapVariable->Set(TEXT("1"), ECVF_SetByCode);
	}

	Originals::OnStart(__this);
}

void AthenaAIServicePlayerBots::LoadModule()
{
	FMemoryLibrary::Rel32Swap_Lea(0x5EE0504, InitializeMMRInfos);
	FMemoryLibrary::DetourHook(0x5ee9524, WaitForMatchAssignmentReady, Originals::WaitForMatchAssignmentReady);
	FMemoryLibrary::DetourHook(0x5edf374, OnPlayerBotSpawned, Originals::OnPlayerBotSpawned);
	FMemoryLibrary::VFTHook(UAthenaAIServicePlayerBots::GetDefaultObj()->VTable, 0x56, OnStart, Originals::OnStart);
}