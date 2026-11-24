#pragma once
#include "CoreMinimal.h"

class FortAthenaCreativePortal
{
public:
	static UFortLevelSaveComponent* GetSaveComponent(AFortAthenaCreativePortal* __this);
	static FString GetIslandID(AFortAthenaCreativePortal* __this);
	static bool HasTeleportingPawns(AFortAthenaCreativePortal* __this);
	static bool UnloadPlot(AFortAthenaCreativePortal* __this);
	static void ReleasePortal(AFortAthenaCreativePortal* __this);
	static void LoadPlotForUser(AFortAthenaCreativePortal* __this, const FUniqueNetIdRepl& PlayerId, const UFortCreativeRealEstatePlotItem* PlotItem);
	static void LoadPlotForUserMnemoic(AFortAthenaCreativePortal* __this, FUniqueNetIdRepl& PlayerId, const FString& InMnemonic, bool bCalledByModerator);
	static void WaitForPlayerTeleportsAndPlotLoadComplete(AFortAthenaCreativePortal* __this, const FUniqueNetIdRepl& PlayerId, TWeakObjectPtr<UFortCreativeRealEstatePlotItem> WeakPlotItemPtr);
	static void RemoveTeleportingPawn(AFortAthenaCreativePortal* __this, const AFortPlayerPawn* PlayerPawn);
	static void FinishPlayerTeleport(AFortAthenaCreativePortal* __this, AFortPlayerStartCreative* PlayerStart, TWeakObjectPtr<AFortPlayerPawn> WeakPawnPtr, bool bTeleportedToIslandStart, int32 RetryCount);
	static void TeleportPlayer(AFortAthenaCreativePortal* __this, AFortPlayerPawn* PlayerPawn, const FRotator& TeleportRotation);
	static void TeleportPlayerToLinkedVolume(AFortAthenaCreativePortal* __this, AFortPlayerPawn* PlayerPawn, bool bUseSpawnTags);
	static DEFINE_FUNCTION(execTeleportPlayer);
	static DEFINE_FUNCTION(execTeleportPlayerToLinkedVolume);
	static void LoadModule();
};