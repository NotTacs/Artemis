#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/Json/Public/Dom/JsonObject.h"

class FortGameModeAthena
{
private:
	class Originals
	{
	public:
		static inline void (*StartNewSafeZonePhase)(AFortGameModeAthena* __this, int32 NewSafeZonePhase);
		static inline void (*FinishWorldInitialization)(AFortGameModeAthena* __this, AFortWorldManager* WorldManager);
		static inline void (*FinishRestartPlayer)(AFortGameModeAthena* __this, AController* NewPlayer, const FRotator& StartRotation);
		static inline void (*CreateAIDirector)(AFortGameModeAthena* __this);
		static inline void (*UpdateLootForBuildingContainers)(AFortGameModeAthena* __this);
	};

public:
	static void FinishWorldInitialization(AFortGameModeAthena* __this, AFortWorldManager* WorldManager);
	static void OnPlaylistDataLoaded(AFortGameModeAthena* __this);
	static void OverrideAISettings(AFortGameModeAthena* __this, UAthenaAISettings* NewAISettings);
	static void OnGivenMatchAssignment(AFortGameModeAthena* __this, bool bSuccess, TSharedPtr<FJsonObject>& MatchOptions);
	static bool ReadyToStartMatch_Implementation(AFortGameModeAthena* __this);
	static APawn* SpawnDefaultPawnFor_Implementation(AFortGameModeAthena* __this, AFortPlayerControllerAthena* NewPlayer, AActor* StartSpot);
	static TSubclassOf<AGameSession>* GetGameSessionClass(AFortGameModeAthena* __this, TSubclassOf<AGameSession>* OutClass);
	static void StartNewSafeZonePhase(AFortGameModeAthena* __this, int32 NewSafeZonePhase);
	static void FinishRestartPlayer(AFortGameModeAthena* __this, AController* NewPlayer, const FRotator& StartRotation);
	static void CreateAIDirector(AFortGameModeAthena* __this);
	static void ApplyPlaylistLootTables(AFortGameModeAthena* __this);
	static void PerformLootTableSyncLoadForActiveGameFeaturePlugins(AFortGameModeAthena* __this);
	static void HandlePostLoadedStreamingGameFeatureData(AFortGameModeAthena* __this);
	static void ProcessAsyncRangedLoadDataTablesForGameFeatureData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData, const FGameplayTagContainer& PlaylistContextTags, TArray<FSoftObjectPath>& OutPathsToLoad);
	static void ProcessAsyncLootDataForGameFeatureData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData, const FGameplayTagContainer& PlaylistContextTags, TArray<FSoftObjectPath>& OutPathsToLoad);
	static void PerformAsyncLoadForGameFeatureLootData(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData);
	static void AddGameFeature(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData);
	static void RemoveGameFeature(AFortGameModeAthena* __this, const UFortGameFeatureData* GameFeatureData);
	static void UpdateLootForBuildingContainers(AFortGameModeAthena* __this);
	static void LoadModule();
};