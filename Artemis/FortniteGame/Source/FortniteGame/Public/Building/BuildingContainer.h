#pragma once
#include "CoreMinimal.h"

class BuildingContainer
{
public:
	static void UninitializeTierGroupData(ABuildingContainer* __this);
	static void InitializeTierGroupData(ABuildingContainer* __this, EFortBuildingPersistentState PersistentState, bool bFirstUnInitialize);
	static void ModifyLootDrops(ABuildingContainer* __this, TArray<FFortItemEntry>& PickedLootList, AFortPlayerController* FortPC);
	static bool SpawnLoot(ABuildingContainer* __this, AFortPlayerPawn* PlayerPawn, const EFortPickupSourceTypeFlag InSourceTypeFlag, const EFortPickupSpawnSource InSpawnSource, const bool bInOption);
	static void OnBecomeRelevant(ABuildingContainer* __this);
	static bool AthenaPostApplyPlaylistDataTables(ABuildingContainer* __this, bool bReInitializeTierGroups);	static void LoadModule();
};