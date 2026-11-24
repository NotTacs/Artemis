#include "pch.h"
#include "../Public/FortLevelSaveComponent.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Restricted/NotForLicensees/Plugins/OnlineGameplayFramework/Source/SidecarSys/Public/SidecarDss.h"
#include "Engine/Plugins/Experimental/ControlFlows/Source/ControlFlows/Public/ControlFlowManager.h"

void FortLevelSaveComponent::CancelQueuedUnloadIfLoading(UFortLevelSaveComponent* __this, const UFortCreativeRealEstatePlotItem* PlotItem)
{
	const UFortCreativeRealEstatePlotItem* LoadedPlot = __this->LoadedPlot;

	if (!LoadedPlot || !PlotItem || LoadedPlot->InstanceID.Equals(PlotItem->InstanceID, ESearchCase::IgnoreCase))
	{
		return;
	}

	UE_LOG(LogFort, Log, TEXT("CancelQueuedUnloadIfLoading canceled a valid %s"), __this->UnloadEnqueuedHandle.IsValid() ? TEXT("VALID") : TEXT("INVALID"));

	if (__this->UnloadEnqueuedHandle.IsValid())
	{
		__this->PostFlowDelegate.Remove(__this->UnloadEnqueuedHandle);
		__this->UnloadEnqueuedHandle.Reset();
	}
}

void FortLevelSaveComponent::SetInitialDataToLoadUserPlot(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem)
{
	__this->bIsLoaded = false;
	__this->bIsLoadingForUser = true;
	__this->AccountIdOfOwner = AccountIdToLoad;

	if (__this->LoadedPlot != PlotItem)
	{
		__this->LoadedPlot = const_cast<UFortCreativeRealEstatePlotItem*>(PlotItem);
		__this->LoadedPlotInstanceId = PlotItem ? PlotItem->InstanceID : FString();
	}
}

void FortLevelSaveComponent::BroadcastStartPlotLoadForUser(UFortLevelSaveComponent* __this, bool bSucceeded, const wchar_t* ErrorCode)
{
	__this->OnStartPlotLoadForUser.Broadcast(FAsyncTaskResult(bSucceeded, ErrorCode));
}

void FortLevelSaveComponent::CloudLoadFinished(UFortLevelSaveComponent* __this, bool bSucceeded, const wchar_t* ErrorCode, TSharedRef<FControlFlowNode> FlowHandle)
{
	__this->CloudLoadFinished(FAsyncTaskResult(bSucceeded, ErrorCode), FlowHandle);
}

void FortLevelSaveComponent::LoadFromDssAsync(UFortLevelSaveComponent* __this, TSharedRef<FControlFlowNode> FlowHandle, bool bLock)
{
	const FString& CreativeModeAppName = *reinterpret_cast<FString*>(InSDKUtils::GetImageBase() + 0xb521ba8);
	const FString AccountIdDebugString = UFortKismetLibrary::GetDebugStringForUniqueId(__this->AccountIdOfOwner);

	USidecarDss* Sidecar = __this->GetSidecarDss();
	if (!Sidecar)
	{
		UE_LOG(LogFortLevelSaveComponent, Warning, TEXT("Unable to get sidecar when loading cloud save %s for user %s"), *__this->LoadedPlotInstanceId, *AccountIdDebugString);
		CloudLoadFinished(__this, false, TEXT("cloudstorage_unavailable"), FlowHandle);
		return;
	}

	const FString SavePath = __this->GetPersonalCloudSavePath();
	UE_LOG(LogFortLevelSaveComponent, Verbose, TEXT("Loading cloud save %s for user %s from %s."), *__this->LoadedPlotInstanceId, *AccountIdDebugString, *SavePath);

	const FOnDssFileComplete CompletionDelegate = FOnDssFileComplete::CreateWeakLambda(__this, [__this, bLock, SavePath, FlowHandle](bool bSucceeded, const TArray<uint8>& FileContents)
	{
		OnDssDownloadComplete(__this, bSucceeded, FileContents, bLock, SavePath, FlowHandle);
	});

	if (bLock)
	{
		SidecarDss::DssCheckout(Sidecar, CreativeModeAppName, SavePath, true, CompletionDelegate);
	}
	else
	{
		SidecarDss::DssDownload(Sidecar, CreativeModeAppName, SavePath, CompletionDelegate);
	}
}

void FortLevelSaveComponent::OnDssDownloadComplete(UFortLevelSaveComponent* __this, bool bSucceeded, const TArray<uint8>& FileContents, bool bLock, const FString& SavePath, TSharedRef<FControlFlowNode> FlowHandle)
{
	__this->bFileCheckedOut = bSucceeded && bLock;

	if (!bSucceeded)
	{
		UE_LOG(LogFortLevelSaveComponent, Warning, TEXT("Failed to read user file %s - %s!"), *SavePath, __this->GetFullNameW().c_str());
		CloudLoadFinished(__this, false, TEXT("cloudstorage_unavailable"), FlowHandle);
		return;
	}

	if (FileContents.Num() == 0)
	{
		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("No cloud save found. Loading default record for user %s cloudsave=%s - %s."), *UFortKismetLibrary::GetDebugStringForUniqueId(__this->AccountIdOfOwner), *SavePath, __this->GetFullNameW().c_str());
		LoadFromDefault(__this, FlowHandle);
		return;
	}

	UE_LOG(LogFortLevelSaveComponent, Verbose, TEXT("Successfully downloaded %s - %s."), *SavePath, __this->GetFullNameW().c_str());
	LoadFromSaveFile(__this, FileContents, FlowHandle);
}

void FortLevelSaveComponent::LoadFromDefault(UFortLevelSaveComponent* __this, TSharedRef<FControlFlowNode> FlowHandle)
{
	__this->ResetLevelRecord();
	if (!__this->LevelRecord)
	{
		CloudLoadFinished(__this, false, TEXT("cloudstorage_unavailable"), FlowHandle);
		return;
	}

	__this->OnFinishedRecordRead(true);
	CloudLoadFinished(__this, true, TEXT(""), FlowHandle);
}

void FortLevelSaveComponent::LoadFromSaveFile(UFortLevelSaveComponent* __this, const TArray<uint8>& FileContents, TSharedRef<FControlFlowNode> FlowHandle)
{
	__this->FileContentsCache.Free();
	__this->FileContentsCache.Append(FileContents.GetDataPtr(), FileContents.Num());
	UE_LOG(LogFortLevelSaveComponent, Verbose, TEXT("Loading level record of size %i"), __this->FileContentsCache.Num());

	TMulticastDelegate<void(const FAsyncTaskResult&)>* OnLevelRecordLoaded = __this->LoadLevelRecordFromFileContentsCache(FlowHandle, true);
	if (!OnLevelRecordLoaded)
	{
		CloudLoadFinished(__this, false, TEXT("read_title_file_failed"), FlowHandle);
		return;
	}

	OnLevelRecordLoaded->AddWeakLambda(__this, [__this, FlowHandle](const FAsyncTaskResult& Result)
	{
		__this->CloudLoadFinished(Result, FlowHandle);
	});
}

void FortLevelSaveComponent::LoadPlotForUser(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem)
{
	LoadPlotForUser(__this, AccountIdToLoad, PlotItem, true);
}

void FortLevelSaveComponent::LoadPlotForUser(UFortLevelSaveComponent* __this, const FUniqueNetIdRepl& AccountIdToLoad, const UFortCreativeRealEstatePlotItem* PlotItem, bool bLock)
{
	const FString AccountIdDebugString = UFortKismetLibrary::GetDebugStringForUniqueId(AccountIdToLoad);
	UE_LOG(LogFortLevelSaveComponent, Verbose, TEXT("Attempting to load plot for user %s on %s"), *AccountIdDebugString, __this->GetFullNameW().c_str());

	AActor* Owner = __this->GetOwner();
	IFortSpatialGameplayInterface* SpatialGameplayInterface = Cast<IFortSpatialGameplayInterface>(Owner);

	const wchar_t* ErrorCode = nullptr;
	if (!SpatialGameplayInterface || (Owner && Owner->GetLocalRole() != ENetRole::ROLE_Authority))
	{
		ErrorCode = TEXT("not_authorized");
	}
	else if (!PlotItem)
	{
		ErrorCode = TEXT("invalid_plot");
	}
	else if (PlotItem->DeletedAt != FDateTime::MaxValue())
	{
		ErrorCode = TEXT("plot_deleted");
	}
	else if (__this->IsBusy())
	{
		ErrorCode = TEXT("queue_busy");
	}

	CancelQueuedUnloadIfLoading(__this, PlotItem);

	if (ErrorCode)
	{
		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("Rejecting plot load for user %s: Failure ErrorCode=%s, Message="), *AccountIdDebugString, ErrorCode);
		BroadcastStartPlotLoadForUser(__this, false, ErrorCode);
		return;
	}

	UFortCreativeRealEstatePlotItemDefinition* PlotDefinition = Cast<UFortCreativeRealEstatePlotItemDefinition>(PlotItem->ItemDefinition);
	if (!PlotDefinition)
	{
		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("Rejecting plot load for user %s. (plot %s not found)"), *AccountIdDebugString, *PlotItem->InstanceID);
		BroadcastStartPlotLoadForUser(__this, false, TEXT("invalid_plot_definition"));
		return;
	}

	UFortAssetManager* AssetManager = Cast<UFortAssetManager>(UEngine::GetEngine()->AssetManager);
	UGameDataBR* GameDataBR = AssetManager ? AssetManager->GameDataBR : nullptr;
	const FPrimaryAssetId PlotAssetId = UKismetSystemLibrary::GetPrimaryAssetIdFromObject(PlotDefinition);

	bool bIsAllowedPlot = false;
	if (GameDataBR)
	{
		for (const FPrimaryAssetId& AllowedPlot : GameDataBR->GetCachedCreativeRealEstatePlots())
		{
			if (AllowedPlot.PrimaryAssetType.Name == PlotAssetId.PrimaryAssetType.Name && AllowedPlot.PrimaryAssetName == PlotAssetId.PrimaryAssetName)
			{
				bIsAllowedPlot = true;
				break;
			}
		}
	}

	if (!bIsAllowedPlot)
	{
		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("Rejecting plot load for user %s. (plot %s was not in the allowed plot list)"), *AccountIdDebugString, PlotDefinition->GetFullNameW().c_str());
		BroadcastStartPlotLoadForUser(__this, false, TEXT("access_denied"));
		return;
	}

	if (__this->RestrictedPlotDefinition && PlotDefinition != __this->RestrictedPlotDefinition)
	{
		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("Unable to load plot for user %s, requested plot doesn't match plot restriction."), *AccountIdDebugString);
		BroadcastStartPlotLoadForUser(__this, false, TEXT("restricted_plot_definition"));
		return;
	}

	AFortVolumeManager* VolumeManager = nullptr;
	EVolumeValidityResult VolumeManagerValidity;
	AFortVolumeManager::GetVolumeManager(Owner, &VolumeManager, &VolumeManagerValidity);
	if (VolumeManager)
	{
		VolumeManager->IncrementUserIslandLoading();
	}

	BroadcastStartPlotLoadForUser(__this, true, TEXT(""));

	__this->bInternalHasFlowInProgress = true;

	FControlFlow& ControlFlow = *__this->GetControlFlow();
	__this->CloseOutLevelRecord(ControlFlow);

	ControlFlow.QueueFunction(TEXT("SetInitialDataToLoadUserPlot")).BindWeakLambda(__this, [__this, AccountIdToLoad, PlotItem]()
	{
		SetInitialDataToLoadUserPlot(__this, AccountIdToLoad, PlotItem);
	});

	ControlFlow.QueueFunction(TEXT("ClearLevelRecordAsync")).BindWeakLambda(__this, [__this]()
	{
		__this->ClearLevelRecordAsync();
	});

	ControlFlow.QueueFunction(TEXT("EnterStateAsync")).BindWeakLambda(__this, [__this, SpatialGameplayInterface]()
	{
		__this->EnterStateAsync(SpatialGameplayInterface, ESpatialLoadingState::ReadOnly);
	});

	ControlFlow.QueueWait(TEXT("ClearVolumeWithCallback")).BindWeakLambda(__this, [__this, SpatialGameplayInterface](TSharedRef<FControlFlowNode> FlowHandle)
	{
		__this->ClearVolumeWithCallback(FlowHandle, SpatialGameplayInterface);
	});

	ControlFlow.QueueWait(TEXT("RemoveDependencies")).BindWeakLambda(__this, [__this](TSharedRef<FControlFlowNode> FlowHandle)
	{
		__this->RemoveDependencies(FlowHandle);
	});

	ControlFlow.QueueFunction(TEXT("EnterStateAsync")).BindWeakLambda(__this, [__this, SpatialGameplayInterface]()
	{
		__this->EnterStateAsync(SpatialGameplayInterface, ESpatialLoadingState::Initializing);
	});

	ControlFlow.QueueFunction(TEXT("SetVolumeToAllowSaving")).BindWeakLambda(__this, [__this]()
	{
		__this->SetVolumeToAllowSaving(true);
	});

	UPlaysetLevelStreamComponent* PlaysetLevelStreamComponent = Owner ? Cast<UPlaysetLevelStreamComponent>(Owner->GetComponentByClass(UPlaysetLevelStreamComponent::StaticClass())) : nullptr;
	if (__this->bLoadPlaysetFromPlot && PlaysetLevelStreamComponent)
	{
		UE_LOG(LogFortLevelSaveComponent, Verbose, TEXT("Attempting to load playset plot for user %s, cloudsave=%s.island."), *AccountIdDebugString, *PlotItem->InstanceID);

		ControlFlow.QueueWait(TEXT("WaitForPlaylistDataLoaded")).BindWeakLambda(__this, [__this](TSharedRef<FControlFlowNode> FlowHandle)
		{
			__this->WaitForPlaylistDataLoaded(FlowHandle);
		});

		if (PlaysetLevelStreamComponent->CurrentPlayset)
		{
			ControlFlow.QueueWait(TEXT("UnloadPlaysetAsync")).BindWeakLambda(PlaysetLevelStreamComponent, [PlaysetLevelStreamComponent](TSharedRef<FControlFlowNode> FlowHandle)
			{
				PlaysetLevelStreamComponent->UnloadPlaysetAsync(FlowHandle, true);
			});
		}

		ControlFlow.QueueWait(TEXT("LoadPlaysetAsync")).BindWeakLambda(__this, [__this, PlotDefinition](TSharedRef<FControlFlowNode> FlowHandle)
		{
			__this->LoadPlaysetAsync(FlowHandle, PlotDefinition->BasePlayset);
		});

		ControlFlow.QueueWait(TEXT("LoadPlaysetAsync")).BindWeakLambda(PlaysetLevelStreamComponent, [PlaysetLevelStreamComponent](TSharedRef<FControlFlowNode> FlowHandle)
		{
			PlaysetLevelStreamComponent->StreamPlaysetAsync(FlowHandle);
		});
	}

	if (UWorld* World = __this->GetWorld())
	{
		AFortGameStateZone* GameState = Cast<AFortGameStateAthena>(World->GameState);
		AFortCreativeRealEstatePlotManager* PlotManager = GameState ? GameState->CreativeRealEstatePlotManager : nullptr;
		if (PlotManager && Owner)
		{
			FActiveRealEstatePlotInfo PlotInfo{};
			PlotInfo.Plot = PlotDefinition;
			PlotInfo.Position = Owner->K2_GetActorLocation();
			PlotManager->ActiveCreativeRealEstatePlots.Add(PlotInfo);
		}
	}

	if (__this->GetSidecarDss())
	{
		ControlFlow.QueueWait(TEXT("LoadFromDssAsync")).BindWeakLambda(__this, [__this, bLock](TSharedRef<FControlFlowNode> FlowHandle)
		{
			LoadFromDssAsync(__this, FlowHandle, bLock);
		});
	}

	ControlFlow.QueueWait(TEXT("ApplySaveToWorldWithCallback")).BindWeakLambda(__this, [__this, SpatialGameplayInterface](TSharedRef<FControlFlowNode> FlowHandle)
	{
		__this->ApplySaveToWorldWithCallback(FlowHandle, SpatialGameplayInterface);
	});

	ControlFlow.QueueWait(TEXT("OnPlotLoadComplete")).BindWeakLambda(__this, [__this](TSharedRef<FControlFlowNode> FlowHandle)
	{
		__this->OnPlotLoadComplete(FlowHandle);
	});

	ControlFlow.ExecuteFlow();
}

void FortLevelSaveComponent::RestoreFilteredPlaysetRecords() /*BIG BOY SCUFF*/
{
	static UPackage* (*CreatePackage)(const wchar_t* PackageName) = decltype(CreatePackage)(InSDKUtils::GetImageBase() + 0xf92240);
	static UPackage* (*LoadPackage)(UPackage* InOuter, const wchar_t* InLongPackageName, uint32 LoadFlags, void* InReaderOverride, void* InstancingContext) = decltype(LoadPackage)(InSDKUtils::GetImageBase() + 0xddd1e0);

	std::vector<UFortPlaysetItemDefinition*> PlaysetsMissingRecord;
	for (int32 Index = 0; Index < UObject::GObjects->Num(); Index++)
	{
		UFortPlaysetItemDefinition* Playset = Cast<UFortPlaysetItemDefinition>(UObject::GObjects->GetByIndex(Index));
		if (Playset && !Playset->IsDefaultObject() && !Playset->LevelSaveRecord && Playset->Outer)
			PlaysetsMissingRecord.push_back(Playset);
	}

	for (UFortPlaysetItemDefinition* Playset : PlaysetsMissingRecord)
	{
		const std::string PackageNameUtf8 = Playset->Outer->Name.GetRawString();
		const std::string AssetNameUtf8 = Playset->Name.GetRawString();
		const std::wstring PackageName(PackageNameUtf8.begin(), PackageNameUtf8.end());
		const std::wstring AssetName(AssetNameUtf8.begin(), AssetNameUtf8.end());
		const std::wstring RecordPackageName = PackageName + L"_LevelSaveRecord";

		UPackage* RecordPackage = LoadPackage(CreatePackage(RecordPackageName.c_str()), PackageName.c_str(), 0, nullptr, nullptr);
		UFortPlaysetItemDefinition* RecordPlayset = RecordPackage ? static_cast<UFortPlaysetItemDefinition*>(StaticFindObjectOG(UFortPlaysetItemDefinition::StaticClass(), RecordPackage, AssetName.c_str(), false)) : nullptr;
		if (!RecordPlayset || !RecordPlayset->LevelSaveRecord)
		{
			UE_LOG(LogFortLevelSaveComponent, Warning, TEXT("Unable to restore LevelSaveRecord for playset %s"), AssetName.c_str());
			continue;
		}

		Playset->LevelSaveRecord = RecordPlayset->LevelSaveRecord;
		if (!Playset->PlaysetPropLevelSaveRecordCollection)
			Playset->PlaysetPropLevelSaveRecordCollection = RecordPlayset->PlaysetPropLevelSaveRecordCollection;

		UE_LOG(LogFortLevelSaveComponent, Log, TEXT("Restored LevelSaveRecord for playset %s (%d instances)"), AssetName.c_str(), Playset->LevelSaveRecord->ActorInstanceRecords.Num());
	}
}

void FortLevelSaveComponent::PlaysetItemDefinitionPostLoad(UFortPlaysetItemDefinition* __this)
{
	__this->UFortItemDefinition::PostLoad();

	if (__this->Access == EFortTemplateAccess::Trusted)
		__this->Access = EFortTemplateAccess::Private;
}

void FortLevelSaveComponent::LoadModule()
{
	FMemoryLibrary::DetourHook(0x200686c, PlaysetItemDefinitionPostLoad);
}
