#pragma once
#include "CoreMinimal.h"

class BuildingContainer
{
	class Originals
	{
	public:
		static inline void (*SetContainerSearched)(ABuildingContainer* __this, AFortPawn* Searcher);
	};
public:
	static void SetContainerSearched(ABuildingContainer* __this, AFortPawn* Searcher);
	static void UninitializeTierGroupData(ABuildingContainer* __this);
	static void InitializeTierGroupData(ABuildingContainer* __this, EFortBuildingPersistentState PersistentState, bool bFirstUnInitialize);
	static void ModifyLootDrops(ABuildingContainer* __this, TArray<FFortItemEntry>& PickedLootList, AFortPlayerController* FortPC);
	static bool SpawnLoot(ABuildingContainer* __this, AFortPlayerPawn* PlayerPawn, const EFortPickupSourceTypeFlag InSourceTypeFlag, const EFortPickupSpawnSource InSpawnSource, const bool bInOption);
	static void OnBecomeRelevant(ABuildingContainer* __this);
	static void OnCeaseRelevant(ABuildingContainer* __this);
	static bool AthenaPostApplyPlaylistDataTables(ABuildingContainer* __this, bool bReInitializeTierGroups);	static void LoadModule();
};