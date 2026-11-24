#pragma once
#include "CoreMinimal.h"

class FControlFlowNode;

class FortLevelSaveComponent
{
private:
	static void CancelQueuedUnloadIfLoading(UFortLevelSaveComponent* __this, const UFortCreativeRealEstatePlotItem* PlotItem);
	static void SetInitialDataToLoadUserPlot(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem);
	static void BroadcastStartPlotLoadForUser(UFortLevelSaveComponent* __this, bool bSucceeded, const wchar_t* ErrorCode);
	static void CloudLoadFinished(UFortLevelSaveComponent* __this, bool bSucceeded, const wchar_t* ErrorCode, TSharedRef<FControlFlowNode> FlowHandle);
	static void LoadFromDssAsync(UFortLevelSaveComponent* __this, TSharedRef<FControlFlowNode> FlowHandle, bool bLock);
	static void OnDssDownloadComplete(UFortLevelSaveComponent* __this, bool bSucceeded, const TArray<uint8>& FileContents, bool bLock, const FString& SavePath, TSharedRef<FControlFlowNode> FlowHandle);
	static void LoadFromSaveFile(UFortLevelSaveComponent* __this, const TArray<uint8>& FileContents, TSharedRef<FControlFlowNode> FlowHandle);
	static void LoadFromDefault(UFortLevelSaveComponent* __this, TSharedRef<FControlFlowNode> FlowHandle);
public:
	static void LoadPlotForUser(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem);
	static void LoadPlotForUser(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem, bool bLock);
	static void PlaysetItemDefinitionPostLoad(UFortPlaysetItemDefinition* __this);
	static void RestoreFilteredPlaysetRecords();
	static void LoadModule();
};
