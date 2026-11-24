#pragma once
#include "CoreMinimal.h"

class FortPlayerControllerAthena
{
private:
	class Originals
	{
	public:
		static inline void (*OnPossess)(AFortPlayerControllerAthena* __this, AFortPlayerPawnAthena* NewPawn);
		static inline void (*PostLogin)(AFortPlayerControllerAthena* __this);
		static inline void (*CreativeModeProfileLoaded)(AFortPlayerControllerAthena* __this);
		static inline void (*ServerSuicide_Implementation)(AFortPlayerControllerAthena* __this);
		static inline void (*ServerRestartPlayer_Implementation)(AFortPlayerControllerAthena* __this);
	};
public:
	static void ServerAcknowledgePossession_Implementation(AFortPlayerControllerAthena* __this, APawn* P);
	static void RemoveAllInventoryItems(AFortPlayerControllerAthena* __this);
	static void RemoveAllInventoryItemsThenReset(AFortPlayerControllerAthena* __this);
	static void ServerExecuteInventoryItem_Implementation(AFortPlayerControllerAthena* __this, const FGuid& ItemGuid);
	static void OnPossess(AFortPlayerControllerAthena* __this, AFortPlayerPawnAthena* NewPawn);
	static bool HasReservedPortal(AFortPlayerControllerAthena* __this);
	static void ReservePortal(AFortPlayerControllerAthena* __this);
	static void OnPlayerPortalReserved(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal);
	static void CreativeModeProfileLoaded(AFortPlayerControllerAthena* __this);
	static void OnCreativeInventoryUpdated(AFortPlayerControllerAthena* __this, const TSet<FString>& TypesChanged, int64 ProfileRvn);
	static void LoadCreativePlots(AFortPlayerControllerAthena* __this);
	static void LoadCreativePlotsFromProfile(AFortPlayerControllerAthena* __this);
	static void ListStarredProjectsForLoadCreativePlotsFromProfile(AFortPlayerControllerAthena* __this, bool bHasLoadedDefaultPlot);
	static void ListStarredProjectsCallback(AFortPlayerControllerAthena* __this, bool bHasLoadedDefaultPlot);
	static void TryLoadDefaultPortalPlot(AFortPlayerControllerAthena* __this);
	static void LoadDefaultPortalPlot(AFortPlayerControllerAthena* __this);
	static void PostLogin(AFortPlayerControllerAthena* __this);
	static void CheckCreativeLinkedVolume(AFortPlayerControllerAthena* __this);
	static void CheckForCreativeExploits(AFortPlayerControllerAthena* __this);
	static void SetupCreativeVolumeCheck(AFortPlayerControllerAthena* __this);
	static void EnableCreativeContentManagerBasedOnPlaylist(AFortPlayerControllerAthena* __this);
	static bool ValidatePlaygroundMode(AFortPlayerControllerAthena* __this);
	static void PreLobbyIslandTeleport(AFortPlayerControllerAthena* __this);
	static void PostLobbyIslandTeleport(AFortPlayerControllerAthena* __this, AFortPlayerPawn* PlayerPawn);
	static void ServerClaimPortal_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerLoadPlotForPortal_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal, const FString& ProjectOrPlotId);
	static void ServerReleasePortal_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerRestartPlayer_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerSuicide_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerTeleportToPlaygroundIslandDock_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerTeleportToPlaygroundLobbyIsland_Implementation(AFortPlayerControllerAthena* __this);
	static void FinishLobbyIslandTeleport(AFortPlayerControllerAthena* __this, AFortPlayerStartCreative* HubStart, int32 RetryCount);
	static bool IsPlayerOnTheirOwnCreativeIsland(AFortPlayerControllerAthena* __this);
	static void MakeNewCreativePlot_Implementation(AFortPlayerControllerAthena* __this, const UFortCreativeRealEstatePlotItemDefinition* PlotType, const FString& Locale, const FString& Title);
	static void ResetMyCurrentCreativePlot_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerReloadCreativePlot_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerResetCurrentVolumeWithoutTeleport_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerStopSavingCreativePlot_Implementation(AFortPlayerControllerAthena* __this);
	static void ServerStartInteractWithIslandPortal_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal);
	static void ServerTeleportViaCreativePortal_Implementation(AFortPlayerControllerAthena* __this, int32 PortalIndex);
	static void ServerTickForDoneTeleporting_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal);
	static bool ServerLoadPlotForPortal_Validate(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal, const FString& PlotItemId);
	static DEFINE_FUNCTION(execPreLobbyIslandTeleport);
	static DEFINE_FUNCTION(execPostLobbyIslandTeleport);
	static void LoadModule();
};