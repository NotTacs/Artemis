#include "pch.h"
#include "../../Public/Athena/FortPlayerControllerAthena.h"
#include "../../Public/Athena/FortCreativePortalManager.h"
#include "../../Public/Athena/FortAthenaCreativePortal.h"
#include "../../Public/Player/FortPlayerControllerGameplay.h"
#include "../../Public/FortLevelSaveComponent.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"
#include <algorithm>
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"


void FortPlayerControllerAthena::ServerAcknowledgePossession_Implementation(AFortPlayerControllerAthena* __this, APawn* P)
{
	static void (*APlayerController__ServerAcknowledgePossession_Implementation)(APlayerController * __this, APawn * P) = decltype(APlayerController__ServerAcknowledgePossession_Implementation)(APlayerController::GetDefaultObj()->VTable[0x122]);
	APlayerController__ServerAcknowledgePossession_Implementation(__this, P);

	IAbilitySystemInterface* Interface = Cast<IAbilitySystemInterface>(P);

	if (Interface == NULL)
		return;

	static void (*UFortGlobals__InitializePlayerGameplayAbilities)(void*) = decltype(UFortGlobals__InitializePlayerGameplayAbilities)(InSDKUtils::GetImageBase() + 0x63edd2c);
	UFortGlobals__InitializePlayerGameplayAbilities(Interface);

	/* TODO: ADD GAMESTATE FUNC HERE*/
}

void FortPlayerControllerAthena::RemoveAllInventoryItems(AFortPlayerControllerAthena* __this)
{
	printf(__FUNCTION__"\n");
	AFortInventory* WorldInventory = __this ? __this->WorldInventory : nullptr;

	if (!WorldInventory)
		return;

	WorldInventory->Inventory.ReplicatedEntries.Free();
	WorldInventory->Inventory.MarkArrayDirty();
	WorldInventory->HandleInventoryLocalUpdate();
}

void FortPlayerControllerAthena::RemoveAllInventoryItemsThenReset(AFortPlayerControllerAthena* __this)
{
	RemoveAllInventoryItems(__this);
	InSDKUtils::CallGameFunction(InSDKUtils::GetVirtualFunction<void (*)(AController*)>(__this, 0x650 / 8), __this);
}

void FortPlayerControllerAthena::ServerExecuteInventoryItem_Implementation(AFortPlayerControllerAthena* __this, const FGuid& ItemGuid)
{
	if (!__this || !__this->WorldInventory)
		return;
	AFortInventory* Inventory = __this->WorldInventory;
	UFortWorldItem** WorldItemPtr = Inventory->Inventory.ItemInstanceMap.Find(ItemGuid);
	UFortWorldItem* WorldItem = WorldItemPtr ? *WorldItemPtr : nullptr;
	if (WorldItem)
	{
		UFortWorldItemDefinition* WorldItemDefinition = Cast<UFortWorldItemDefinition>(WorldItem->ItemEntry.ItemDefinition);
		if (WorldItemDefinition)
		{
			WorldItemDefinition->ServerExecute(WorldItem, __this);
		}
	}
}

void FortPlayerControllerAthena::OnPossess(AFortPlayerControllerAthena* __this, AFortPlayerPawnAthena* NewPawn)
{
	FortPlayerControllerAthena::Originals::OnPossess(__this, NewPawn);
	if (__this->GetLocalRole() == ENetRole::ROLE_Authority)
	{
		if (AFortPlayerState* FortPlayerState = Cast<AFortPlayerState>(__this->PlayerState))
		{
			FortPlayerState->ApplyCustomizationToCharacter(__this, Cast<AFortPlayerPawn>(NewPawn));
			FortPlayerState->ForceNetUpdate();
		}
	}
}

bool FortPlayerControllerAthena::HasReservedPortal(AFortPlayerControllerAthena* __this)
{
	return __this->OwnedPortal != nullptr;
}

void FortPlayerControllerAthena::ReservePortal(AFortPlayerControllerAthena* __this)
{
	if (HasReservedPortal(__this))
	{
		return;
	}

	if (AFortCreativePortalManager* PortalManager = AFortCreativePortalManager::Get(__this))
	{
		FortCreativePortalManager::ReservePortal(PortalManager, __this);
	}
}

void FortPlayerControllerAthena::OnPlayerPortalReserved(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal)
{
	if (!Portal)
	{
		return;
	}

	__this->OwnedPortal = Portal;

	if (__this->PlayerState)
	{
		Portal->SetOwningPlayer(__this->PlayerState->UniqueId);
	}

	TryLoadDefaultPortalPlot(__this);
}

void FortPlayerControllerAthena::CreativeModeProfileLoaded(AFortPlayerControllerAthena* __this)
{
	UFortMcpProfileCreative* CreativeModeProfile = __this->CreativeModeProfile;
	if (CreativeModeProfile && !CreativeModeProfile->ItemsUpdatedDelegate.IsBoundToObject(__this))
	{
		CreativeModeProfile->ItemsUpdatedDelegate.AddWeakLambda(__this, [__this](const TSet<FString>& TypesChanged, int64 ProfileRvn)
		{
			OnCreativeInventoryUpdated(__this, TypesChanged, ProfileRvn);
		});
	}

	FortPlayerControllerAthena::Originals::CreativeModeProfileLoaded(__this);
}

void FortPlayerControllerAthena::OnCreativeInventoryUpdated(AFortPlayerControllerAthena* __this, const TSet<FString>& TypesChanged, int64 ProfileRvn)
{
	static const FString CreativePlotItemType(TEXT("CreativePlot"));
	if (!TypesChanged.Contains(CreativePlotItemType))
	{
		return;
	}

	if (__this->bDeferLoadingPlotsOnCreativeProfileUpdate)
	{
		UE_LOG(LogFort, Log, TEXT("Creative inventory update received but deferring island list refresh"));
		return;
	}

	UE_LOG(LogCreativePlots, Verbose, TEXT("Calling LoadCreativePlots due to creative inventory updated"));
	LoadCreativePlots(__this);
}

void FortPlayerControllerAthena::LoadCreativePlots(AFortPlayerControllerAthena* __this)
{
	if (__this->bIsListingStarredProjects)
	{
		UE_LOG(LogCreativePlots, Log, TEXT("LoadCreativePlots: restarting listing starred projects"));
		__this->bRestartListStarredProjects = true;
	}
	else
	{
		UE_LOG(LogCreativePlots, Log, TEXT("LoadCreativePlots: loading from profile"));
		LoadCreativePlotsFromProfile(__this);
	}
}

void FortPlayerControllerAthena::LoadCreativePlotsFromProfile(AFortPlayerControllerAthena* __this)
{
	UFortMcpProfileCreative* CreativeModeProfile = __this->CreativeModeProfile;
	if (!CreativeModeProfile)
	{
		return;
	}

	for (FCreativeIslandData& Island : __this->CreativeIslands)
	{
		Island.McpId.Free();
		Island.PublishedIslandCode.Free();
	}
	__this->CreativeIslands.Free();

	const TArray<UFortCreativeRealEstatePlotItem*>& Plots = CreativeModeProfile->GetPlots();
	if (Plots)
	{
		for (UFortCreativeRealEstatePlotItem* PlotItem : Plots)
		{
			if (!PlotItem)
			{
				continue;
			}

			FCreativeIslandData Island{};
			Island.McpId = PlotItem->InstanceID;
			Island.IslandName = UKismetTextLibrary::Conv_StringToText(PlotItem->IslandTitle);
			Island.PublishedIslandCode = PlotItem->IslandCode;
			Island.PublishedIslandVersion = PlotItem->LastPublishedVersion;
			Island.LastLoadedDate = PlotItem->LastUsedDate;
			Island.DeletedAt = PlotItem->DeletedAt;
			Island.bIsDeleted = PlotItem->DeletedAt != FDateTime::MaxValue();
			Island.bIsVKProject = false;
			__this->CreativeIslands.Add(Island);
		}
	}

	ListStarredProjectsForLoadCreativePlotsFromProfile(__this, false);
}

void FortPlayerControllerAthena::ListStarredProjectsForLoadCreativePlotsFromProfile(AFortPlayerControllerAthena* __this, bool bHasLoadedDefaultPlot)
{
	__this->bIsListingStarredProjects = true;
	__this->bRestartListStarredProjects = false;

	ListStarredProjectsCallback(__this, bHasLoadedDefaultPlot);
}

void FortPlayerControllerAthena::ListStarredProjectsCallback(AFortPlayerControllerAthena* __this, bool bHasLoadedDefaultPlot)
{
	__this->bIsListingStarredProjects = false;

	if (__this->bRestartListStarredProjects)
	{
		__this->bRestartListStarredProjects = false;
		LoadCreativePlots(__this);
		return;
	}

	__this->CreativeIslands.Sort([](const FCreativeIslandData& A, const FCreativeIslandData& B) {
		return A.LastLoadedDate > B.LastLoadedDate;
	});

	__this->OnRep_CreativeIslands();

	if (!bHasLoadedDefaultPlot)
	{
		TryLoadDefaultPortalPlot(__this);
	}
}

void FortPlayerControllerAthena::TryLoadDefaultPortalPlot(AFortPlayerControllerAthena* __this)
{
	AFortAthenaCreativePortal* OwnedPortal = __this->OwnedPortal;
	if (!OwnedPortal)
	{
		return;
	}

	if (FortAthenaCreativePortal::GetIslandID(OwnedPortal).Num() > 1)
	{
		return;
	}

	if (__this->bIsListingStarredProjects || __this->CreativeIslands.Num() == 0)
	{
		return;
	}

	LoadDefaultPortalPlot(__this);
}

void FortPlayerControllerAthena::LoadDefaultPortalPlot(AFortPlayerControllerAthena* __this)
{
	AFortAthenaCreativePortal* OwnedPortal = __this->OwnedPortal;
	UFortMcpProfileCreative* CreativeModeProfile = __this->CreativeModeProfile;

	if (!OwnedPortal || !CreativeModeProfile || !__this->PlayerState)
	{
		return;
	}

	const FCreativeIslandData* DefaultIsland = nullptr;
	for (const FCreativeIslandData& Island : __this->CreativeIslands)
	{
		if (!Island.bIsDeleted && !Island.bIsVKProject)
		{
			DefaultIsland = &Island;
			break;
		}
	}

	if (!DefaultIsland)
	{
		UE_LOG(LogCreativePlots, Log, TEXT("LoadDefaultPortalPlot: no island to load for %s"), *__this->GetName());
		return;
	}

	const TArray<UFortCreativeRealEstatePlotItem*>& Plots = CreativeModeProfile->GetPlots();
	if (Plots)
	{
		for (UFortCreativeRealEstatePlotItem* Plot : Plots)
		{
			if (Plot && Plot->InstanceID.Equals(DefaultIsland->McpId, ESearchCase::IgnoreCase))
			{
				UE_LOG(LogCreativePlots, Log, TEXT("LoadDefaultPortalPlot: loading %s for %s"), *DefaultIsland->McpId, *__this->GetName());
				FortAthenaCreativePortal::LoadPlotForUser(OwnedPortal, __this->PlayerState->UniqueId, Plot);
				return;
			}
		}
	}

	UE_LOG(LogCreativePlots, Warning, TEXT("LoadDefaultPortalPlot: plot item %s not found in the creative profile"), *DefaultIsland->McpId);
}

void FortPlayerControllerAthena::PostLogin(AFortPlayerControllerAthena* __this)
{
	FortPlayerControllerAthena::Originals::PostLogin(__this);
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	/* BECAUSE FUCKING NO SESSIONS, and the player does not join at the same time as you replicate currentplayistinfo this has to be done*/
	EnableCreativeContentManagerBasedOnPlaylist(__this);

	if (AFortCreativePortalManager::Get(__this))
	{
		ReservePortal(__this);
	}
}

void FortPlayerControllerAthena::CheckCreativeLinkedVolume(AFortPlayerControllerAthena* __this)
{
	AFortVolume* ExpectedVolume = __this->OwnedPortal ? __this->OwnedPortal->GetLinkedVolume() : nullptr;
	if (__this->CreativePlotLinkedVolume != ExpectedVolume)
	{
		__this->SetCreativePlotLinkedVolume(ExpectedVolume);
	}
}

void FortPlayerControllerAthena::CheckForCreativeExploits(AFortPlayerControllerAthena* __this)
{
	AFortPawn* FortPawn = Cast<AFortPawn>(__this->Pawn);
	if (!FortPawn || !__this->PlayerState)
	{
		return;
	}

	AFortVolumeManager* VolumeManager = nullptr;
	EVolumeValidityResult VolumeManagerValidity;
	AFortVolumeManager::GetVolumeManager(__this, &VolumeManager, &VolumeManagerValidity);
	if (!VolumeManager)
	{
		return;
	}

	const FVector PawnLocation = FortPawn->K2_GetActorLocation();
	TArray<AFortVolume*> LocationVolumes;
	VolumeManager->GetVolumesForLocation(PawnLocation, &LocationVolumes);

	AFortVolume* LocationVolume = nullptr;
	for (AFortVolume* Volume : LocationVolumes)
	{
		if (Volume && Volume->GetFortVolumeType() == EFortVolumeType::Hub)
		{
			LocationVolume = Volume;
			break;
		}
	}

	if (!LocationVolume)
	{
		return;
	}

	AFortVolume* PlayerVolume = VolumeManager->GetVolumeForPlayerState(__this->PlayerState);
	if (!PlayerVolume || PlayerVolume == LocationVolume)
	{
		return;
	}

	AFortPlayerStateAthena* PlayerStateAthena = Cast<AFortPlayerStateAthena>(__this->PlayerState);
	if (!PlayerStateAthena || PlayerVolume->WillPlayerRemainInVolume(PlayerStateAthena) == EVolumeWillPlayerRemain::PlayerWillRemain)
	{
		return;
	}

	UE_LOG(LogFort, Log, TEXT("AFortPlayerControllerAthena::CheckForCreativeExploits was called. VolumeManager HandleActorEvents will have more information"));

	if (PlayerVolume->RemoveActor(FortPawn) > 0)
	{
		LocationVolume->AddActorAtLocation(FortPawn, PawnLocation);
	}
}

void FortPlayerControllerAthena::SetupCreativeVolumeCheck(AFortPlayerControllerAthena* __this)
{
	FTimerManager::Get(__this)->SetTimer(__this->CreativeVolumeCheckTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this] {
		FortPlayerControllerAthena::CheckCreativeLinkedVolume(__this);
	}), 1.0f, true);
}

void FortPlayerControllerAthena::EnableCreativeContentManagerBasedOnPlaylist(AFortPlayerControllerAthena* __this)
{
	AFortGameStateAthena* GameStateAthena = __this->GetWorld() ? Cast< AFortGameStateAthena>(__this->GetWorld()->GameState) : nullptr;
	if (!GameStateAthena || !GameStateAthena->IsCreativeOrPlaygroundModePlaylist())
	{
		return;
	}

	if (!FTimerManager::Get(__this)->IsTimerActive(__this->CreativeVolumeCheckTimerHandle))
	{
		SetupCreativeVolumeCheck(__this);
	}

	if (!FTimerManager::Get(__this)->IsTimerActive(__this->CreativeExploitsTimerHandle))
	{
		FTimerManager::Get(__this)->SetTimer(__this->CreativeExploitsTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this] {
			FortPlayerControllerAthena::CheckForCreativeExploits(__this);
		}), 1.0f, true);
	}

	if (__this->CreativeUserContentManager)
	{
		return;
	}

	TSubclassOf<UClass> ContentManagerClass = FFortAssets::GetSubclassOf(__this->CreativeUserContentManagerClassSoftClassPtr);
	if (!ContentManagerClass)
	{
		return;
	}

	__this->CreativeUserContentManager = NewObject<UCreativeUserContentManager>(__this, ContentManagerClass);
}

bool FortPlayerControllerAthena::ValidatePlaygroundMode(AFortPlayerControllerAthena* __this)
{
	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* GameStateAthena = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	return GameStateAthena && GameStateAthena->IsCreativeOrPlaygroundModePlaylist();
}

void FortPlayerControllerAthena::PreLobbyIslandTeleport(AFortPlayerControllerAthena* __this)
{
	FortPlayerControllerGameplay::StopCreativeFly(__this);
}

void FortPlayerControllerAthena::PostLobbyIslandTeleport(AFortPlayerControllerAthena* __this, AFortPlayerPawn* PlayerPawn)
{
	if (!PlayerPawn)
	{
		return;
	}

	if (AFortCreativePortalManager* CreativePortalManager = AFortCreativePortalManager::Get(__this))
	{
		FortCreativePortalManager::UpdateAllPortalStatus(CreativePortalManager);
	}
}

void FortPlayerControllerAthena::ServerClaimPortal_Implementation(AFortPlayerControllerAthena* __this)
{
	ReservePortal(__this);
}

void FortPlayerControllerAthena::ServerLoadPlotForPortal_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal, const FString& ProjectOrPlotId)
{
	if (!Portal || ProjectOrPlotId.IsEmpty() || !__this->CreativeModeProfile)
	{
		return;
	}

	AFortPlayerStateAthena* OwningPlayerState = Portal->GetPlayerState();
	if (OwningPlayerState && OwningPlayerState != __this->PlayerState)
	{
		return;
	}

	if (const TArray<UFortCreativeRealEstatePlotItem*>& Plots = __this->CreativeModeProfile->GetPlots())
	{
		for (const UFortCreativeRealEstatePlotItem* Plot : Plots)
		{
			if (Plot && ProjectOrPlotId.Equals(Plot->InstanceID, ESearchCase::IgnoreCase))
			{
				FortAthenaCreativePortal::LoadPlotForUser(Portal, __this->GetGameAccountId(), Plot);
				return;
			}
		}
	}

	UE_LOG(LogCreativePlots, Warning, TEXT("AFortPlayerControllerAthena::ServerLoadPlotForPortal - %s is not one of the player's islands"), *ProjectOrPlotId);
}

void FortPlayerControllerAthena::ServerReleasePortal_Implementation(AFortPlayerControllerAthena* __this)
{
	if (!__this->OwnedPortal)
	{
		return;
	}

	if (AFortCreativePortalManager* CreativePortalManager = AFortCreativePortalManager::Get(__this))
	{
		FortCreativePortalManager::ReleasePortal(CreativePortalManager, __this->OwnedPortal);
	}
}

void FortPlayerControllerAthena::ServerRestartPlayer_Implementation(AFortPlayerControllerAthena* __this)
{
	static void (*FortPlayerControllerZone__ServerRestartPlayer_Implementation)(void*) = decltype(FortPlayerControllerZone__ServerRestartPlayer_Implementation)(AFortPlayerControllerZone::GetDefaultObj()->VTable[0x11A]);

	UWorld* World = __this->GetWorld();
	AGameModeBase* GameMode = World ? World->AuthorityGameMode : nullptr;
	AFortGameStateAthena* GameStateAthena = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	AFortPawn* FortPawn = Cast<AFortPawn>(__this->Pawn);
	const bool bCanRespawn = (GameStateAthena && GameStateAthena->IsCreativeOrPlaygroundModePlaylist()) || __this->IsPlayerInAMinigame();
	if (GameMode && bCanRespawn && (!FortPawn || FortPawn->bIsDying))
	{
		if (__this->Pawn)
			__this->UnPossess();

		GameMode->RestartPlayer(__this);
		return;
	}

	/*SCUFFIUM ABOVE*/

	FortPlayerControllerZone__ServerRestartPlayer_Implementation(__this);
}

void FortPlayerControllerAthena::ServerSuicide_Implementation(AFortPlayerControllerAthena* __this)
{
	static void (*FortPlayerControllerZone__ServerSuicide_Implementation)(void*) = decltype(FortPlayerControllerZone__ServerSuicide_Implementation)(AFortPlayerControllerZone::GetDefaultObj()->VTable[0x298]);
	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* GameStateAthena = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	const bool bCanSuicide = (GameStateAthena && GameStateAthena->IsCreativeOrPlaygroundModePlaylist()) || __this->IsPlayerInAMinigame();
	if (!bCanSuicide)
	{
		return;
	}

	FortPlayerControllerZone__ServerSuicide_Implementation(__this);
}

void FortPlayerControllerAthena::ServerTeleportToPlaygroundIslandDock_Implementation(AFortPlayerControllerAthena* __this)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(__this->Pawn);
	AGameModeBase* GameMode = __this->GetWorld() ? __this->GetWorld()->AuthorityGameMode : nullptr;

	if (!ValidatePlaygroundMode(__this) || !PlayerPawn || !GameMode)
	{
		return;
	}

	if (AActor* PlayerStart = GameMode->ChoosePlayerStart(__this))
	{
		PlayerPawn->K2_TeleportTo(PlayerStart->K2_GetActorLocation(), PlayerStart->K2_GetActorRotation());
	}
}

void FortPlayerControllerAthena::ServerTeleportToPlaygroundLobbyIsland_Implementation(AFortPlayerControllerAthena* __this)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(__this->Pawn);
	AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(__this->PlayerState);

	if (!ValidatePlaygroundMode(__this) || !PlayerPawn || !PlayerState || __this->bIsTeleportingToLobby)
	{
		return;
	}

	AFortPlayerStartCreative* DockTagStart = nullptr;
	AFortPlayerStartCreative* AnyHubStart = nullptr;

	for (TActorIterator<AFortPlayerStartCreative> It(__this->GetWorld()); It; ++It)
	{
		AFortPlayerStartCreative* PlayerStart = *It;
		if (!IsValid(PlayerStart))
		{
			continue;
		}

		AFortVolume* LinkedVolume = PlayerStart->GetLinkedVolume();
		if (!LinkedVolume || LinkedVolume->GetFortVolumeType() != EFortVolumeType::Hub)
		{
			continue;
		}

		if (!PlayerStart->CanClaim(__this, false, false))
		{
			continue;
		}

		if (PlayerStart->PlayerStartTags.HasTag(UFortGlobals::GameplayTags()->PlaygroundIslandDockTag()))
		{
			DockTagStart = PlayerStart;
			break;
		}

		if (!AnyHubStart)
		{
			AnyHubStart = PlayerStart;
		}
	}

	__this->bWantsToRespawnIntoCreativeHUB = true;

	AFortPlayerStartCreative* HubStart = DockTagStart ? DockTagStart : AnyHubStart;
	AActor* SpawnStart = HubStart;
	if (HubStart)
	{
		HubStart->Claim(PlayerState);
	}
	else if (AGameModeBase* GameMode = __this->GetWorld()->AuthorityGameMode)
	{
		SpawnStart = GameMode->ChoosePlayerStart(__this);
		HubStart = Cast<AFortPlayerStartCreative>(SpawnStart);
	}

	if (!SpawnStart)
	{
		UE_LOG(LogFort, Warning, TEXT("AFortPlayerControllerAthena::ServerTeleportToPlaygroundLobbyIsland - no free hub player start for %s"), *GetNameSafe(__this));
		__this->bWantsToRespawnIntoCreativeHUB = false;
		return;
	}

	__this->bIsTeleportingToLobby = true;

	PreLobbyIslandTeleport(__this);

	const FVector SpawnLocation = SpawnStart->K2_GetActorLocation();
	const FRotator SpawnRotation = SpawnStart->K2_GetActorRotation();

	PlayerState->RespawnData.bRespawnDataAvailable = true;
	PlayerState->RespawnData.bClientIsReady = false;
	PlayerState->RespawnData.bServerIsReady = false;
	PlayerState->RespawnData.RespawnLocation = SpawnLocation;
	PlayerState->RespawnData.RespawnRotation = SpawnRotation;
	PlayerState->RespawnData.RespawnCameraDistance = 0.0f;

	__this->ClientStartRespawnPreparation(SpawnLocation, SpawnRotation, 0.0f, FName(L"CreativeHub", EFindName::FNAME_Add), __this->ClientTravelToCreativeHubText);
	__this->bPlayerIsWaiting = true;

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		FTimerHandle FinishTeleportTimerHandle{};
		TimerManager->SetTimer(FinishTeleportTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, HubStart]()
		{
			FinishLobbyIslandTeleport(__this, HubStart, 0);
		}), 0.1f, false);
	}
}

void FortPlayerControllerAthena::FinishLobbyIslandTeleport(AFortPlayerControllerAthena* __this, AFortPlayerStartCreative* HubStart, int32 RetryCount)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(__this->Pawn);
	AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(__this->PlayerState);
	if (!PlayerPawn || !PlayerState || !PlayerState->RespawnData.bRespawnDataAvailable)
	{
		if (PlayerState && IsValid(HubStart))
		{
			HubStart->RemoveClaim(PlayerState->UniqueId);
		}

		__this->bPlayerIsWaiting = false;
		__this->bIsTeleportingToLobby = false;
		return;
	}

	PlayerState->RespawnData.bServerIsReady = true;
	if (!PlayerState->RespawnData.bClientIsReady && RetryCount < 100)
	{
		if (FTimerManager* TimerManager = FTimerManager::Get(__this))
		{
			FTimerHandle RetryHandle{};
			TimerManager->SetTimer(RetryHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, HubStart, RetryCount]()
			{
				FinishLobbyIslandTeleport(__this, HubStart, RetryCount + 1);
			}), 0.1f, false);
			return;
		}
	}

	const FVector SpawnLocation = PlayerState->RespawnData.RespawnLocation;
	const FRotator SpawnRotation = PlayerState->RespawnData.RespawnRotation;
	PlayerState->RespawnData.bRespawnDataAvailable = false;
	PlayerState->RespawnData.bClientIsReady = false;
	PlayerState->RespawnData.bServerIsReady = false;

	PlayerPawn->K2_TeleportTo(SpawnLocation, SpawnRotation);
	__this->SetControlRotation(SpawnRotation);
	__this->bPlayerIsWaiting = false;
	__this->bWantsToRespawnIntoCreativeHUB = false;
	__this->bIsTeleportingToLobby = false;

	if (IsValid(HubStart))
	{
		HubStart->RemoveClaim(PlayerState->UniqueId);
	}

	PostLobbyIslandTeleport(__this, PlayerPawn);
}

bool FortPlayerControllerAthena::IsPlayerOnTheirOwnCreativeIsland(AFortPlayerControllerAthena* __this)
{
	return __this->CreativePlotLinkedVolume && __this->OwnsIslandVolume(__this->CreativePlotLinkedVolume);
}

void FortPlayerControllerAthena::MakeNewCreativePlot_Implementation(AFortPlayerControllerAthena* __this, const UFortCreativeRealEstatePlotItemDefinition* PlotType, const FString& Locale, const FString& Title)
{
	if (!PlotType || !__this->CreativeModeProfile)
	{
		return;
	}

	if (Locale.IsEmpty())
	{
		UE_LOG(LogFort, Error, TEXT("AFortPlayerControllerAthena::MakeNewCreativePlot - Could not determine Locale for Island."));
		__this->ClientBroadcastOnMakeNewCreativePlotFinished(false, UKismetTextLibrary::Conv_StringToText(FString(L"Could not determine Locale for Island.")));
		return;
	}

	int32 MaxIslands = 0;
	int32 NumIslands = 0;
	if (!__this->IsUnderPlotLimit(&MaxIslands, &NumIslands, false))
	{
		const std::wstring Reason = L"Too many islands (Max = " + std::to_wstring(MaxIslands) + L", Current = " + std::to_wstring(NumIslands) + L"). Delete some to make space.";
		UE_LOG(LogFort, Error, TEXT("AFortPlayerControllerAthena::MakeNewCreativePlot - %s"), Reason.c_str());
		__this->ClientBroadcastOnMakeNewCreativePlotFinished(false, UKismetTextLibrary::Conv_StringToText(FString(Reason.c_str())));
		return;
	}

	FDedicatedServerUrlContext Context(FMcpQueryComplete::CreateUObject(__this, &AFortPlayerControllerAthena::OnMakeNewCreativePlotComplete));

	const FString TemplateId = UKismetSystemLibrary::Conv_PrimaryAssetIdToString(UKismetSystemLibrary::GetPrimaryAssetIdFromObject(const_cast<UFortCreativeRealEstatePlotItemDefinition*>(PlotType)));
	__this->CreativeModeProfile->CreateNewIsland(TemplateId, Locale, Title, &Context);
}

void FortPlayerControllerAthena::ResetMyCurrentCreativePlot_Implementation(AFortPlayerControllerAthena* __this)
{
	if (!IsPlayerOnTheirOwnCreativeIsland(__this))
	{
		return;
	}

	if (UFortLevelSaveComponent* LevelSaveComponent = Cast<UFortLevelSaveComponent>(__this->CreativePlotLinkedVolume->GetComponentByClass(UFortLevelSaveComponent::StaticClass())))
	{
		LevelSaveComponent->ResetLevelRecord();
	}
}

void FortPlayerControllerAthena::ServerReloadCreativePlot_Implementation(AFortPlayerControllerAthena* __this)
{
	if (!IsPlayerOnTheirOwnCreativeIsland(__this))
	{
		return;
	}

	UFortLevelSaveComponent* LevelSaveComponent = Cast<UFortLevelSaveComponent>(__this->CreativePlotLinkedVolume->GetComponentByClass(UFortLevelSaveComponent::StaticClass()));
	if (LevelSaveComponent && LevelSaveComponent->LoadedPlot)
	{
		FortLevelSaveComponent::LoadPlotForUser(LevelSaveComponent, LevelSaveComponent->AccountIdOfOwner, LevelSaveComponent->LoadedPlot, false);
	}
}

void FortPlayerControllerAthena::ServerResetCurrentVolumeWithoutTeleport_Implementation(AFortPlayerControllerAthena* __this)
{
	AFortVolume* CurrentVolume = __this->GetCurrentVolume();
	if (!CurrentVolume || CurrentVolume != __this->CreativePlotLinkedVolume)
	{
		return;
	}

	ResetMyCurrentCreativePlot_Implementation(__this);
}

void FortPlayerControllerAthena::ServerStopSavingCreativePlot_Implementation(AFortPlayerControllerAthena* __this)
{
	if (!IsPlayerOnTheirOwnCreativeIsland(__this))
	{
		return;
	}

	if (UFortLevelSaveComponent* LevelSaveComponent = Cast<UFortLevelSaveComponent>(__this->CreativePlotLinkedVolume->GetComponentByClass(UFortLevelSaveComponent::StaticClass())))
	{
		LevelSaveComponent->bIsAutoSaving = false;
	}
}

void FortPlayerControllerAthena::ServerStartInteractWithIslandPortal_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal)
{
	AFortPlayerPawn* PlayerPawn = Cast<AFortPlayerPawn>(__this->Pawn);
	if (!Portal || !PlayerPawn || !Portal->IsPortalOpen() || !Portal->LinkedVolume)
	{
		return;
	}

	FortAthenaCreativePortal::TeleportPlayerToLinkedVolume(Portal, PlayerPawn, true);
}

void FortPlayerControllerAthena::ServerTeleportViaCreativePortal_Implementation(AFortPlayerControllerAthena* __this, int32 PortalIndex)
{
	AFortCreativePortalManager* CreativePortalManager = AFortCreativePortalManager::Get(__this);
	if (!CreativePortalManager || PortalIndex < 0 || PortalIndex >= CreativePortalManager->AllPortals.Num())
	{
		return;
	}

	ServerStartInteractWithIslandPortal_Implementation(__this, CreativePortalManager->AllPortals[PortalIndex]);
}

void FortPlayerControllerAthena::ServerTickForDoneTeleporting_Implementation(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal)
{
	if (!Portal || FortAthenaCreativePortal::HasTeleportingPawns(Portal))
	{
		return;
	}

	__this->bDelayedTeleporting = false;
}

bool FortPlayerControllerAthena::ServerLoadPlotForPortal_Validate(AFortPlayerControllerAthena* __this, AFortAthenaCreativePortal* Portal, const FString& PlotItemId)
{
	if (!Portal || !Portal->GetLinkedVolume() || PlotItemId.IsEmpty())
	{
		return false;
	}

	if (!Portal->GetOwningPlayerState())
	{
		return true;
	}

	return Portal->GetOwningPlayerState() == Cast<AFortPlayerState>(__this->PlayerState);
}

DEFINE_FUNCTION(FortPlayerControllerAthena::execPreLobbyIslandTeleport)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	FortPlayerControllerAthena::PreLobbyIslandTeleport(Cast<AFortPlayerControllerAthena>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortPlayerControllerAthena::execPostLobbyIslandTeleport)
{
	P_GET_OBJECT(AFortPlayerPawn, PlayerPawn);
	P_FINISH;
	P_NATIVE_BEGIN;
	FortPlayerControllerAthena::PostLobbyIslandTeleport(Cast<AFortPlayerControllerAthena>(Context), PlayerPawn);
	P_NATIVE_END;
}

void FortPlayerControllerAthena::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x122, ServerAcknowledgePossession_Implementation);

	FMemoryLibrary::PatchBytesWithCall(0x5FA4D99,
		{ 0x48, 0x8B, 0x03, 0x48, 0x8B, 0xCB, 0xFF, 0x90, 0x50, 0x06, 0x00, 0x00 },
		{ 0x48, 0x8B, 0xCB },
		RemoveAllInventoryItemsThenReset);

	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x22C, ServerExecuteInventoryItem_Implementation);
	FMemoryLibrary::DetourHook(0x6003998, OnPossess, Originals::OnPossess);
	FMemoryLibrary::DetourHook(0x6008064, PostLogin, Originals::PostLogin);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x3B8, CreativeModeProfileLoaded, Originals::CreativeModeProfileLoaded);
	FMemoryLibrary::Rel32Swap_Lea(0x5FEA530, EnableCreativeContentManagerBasedOnPlaylist);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x4CC, ServerLoadPlotForPortal_Validate);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x11A, ServerRestartPlayer_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x298, ServerSuicide_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x4CD, ServerLoadPlotForPortal_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x4EA, ServerReleasePortal_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x4EC, ServerClaimPortal_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x544, ServerTeleportToPlaygroundIslandDock_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x546, ServerTeleportToPlaygroundLobbyIsland_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x537, MakeNewCreativePlot_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x53E, ResetMyCurrentCreativePlot_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x51D, ServerReloadCreativePlot_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x52F, ServerResetCurrentVolumeWithoutTeleport_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x51F, ServerStopSavingCreativePlot_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x50C, ServerStartInteractWithIslandPortal_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x515, ServerTeleportViaCreativePortal_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x50D, ServerTickForDoneTeleporting_Implementation);
	FMemoryLibrary::ExecHook(AFortPlayerControllerAthena::StaticClass()->FindFunctionByName(FName(L"PreLobbyIslandTeleport", EFindName::FNAME_Add)), execPreLobbyIslandTeleport);
	FMemoryLibrary::ExecHook(AFortPlayerControllerAthena::StaticClass()->FindFunctionByName(FName(L"PostLobbyIslandTeleport", EFindName::FNAME_Add)), execPostLobbyIslandTeleport);

}