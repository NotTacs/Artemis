#include "pch.h"
#include "../../Public/Athena/FortAthenaCreativePortal.h"
#include "../../Public/FortLevelSaveComponent.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

UFortLevelSaveComponent* FortAthenaCreativePortal::GetSaveComponent(AFortAthenaCreativePortal* __this)
{
	if (!__this->LinkedVolume)
	{
		return nullptr;
	}

	return Cast<UFortLevelSaveComponent>(__this->LinkedVolume->GetComponentByClass(UFortLevelSaveComponent::StaticClass()));
}

FString FortAthenaCreativePortal::GetIslandID(AFortAthenaCreativePortal* __this)
{
	if (UFortLevelSaveComponent* SaveComponent = GetSaveComponent(__this))
	{
		return SaveComponent->LoadedPlotInstanceId;
	}

	return FString();
}

bool FortAthenaCreativePortal::UnloadPlot(AFortAthenaCreativePortal* __this)
{

	if (!__this->HasAuthority())
	{
		return false;
	}

	UFortLevelSaveComponent* SaveComponent = GetSaveComponent(__this);
	if (!SaveComponent || SaveComponent->bIsUnloading)
	{
		return false;
	}

	return SaveComponent->UnloadPlot();
}

void FortAthenaCreativePortal::ReleasePortal(AFortAthenaCreativePortal* __this)
{
	if (!__this->HasAuthority() || __this->bReleasingPortal)
	{
		return;
	}

	__this->bReleasingPortal = true;

	if (!GetSaveComponent(__this) || GetIslandID(__this).IsEmpty() || !UnloadPlot(__this))
	{
		__this->OnUnloadPlotComplete();
	}
}

bool FortAthenaCreativePortal::HasTeleportingPawns(AFortAthenaCreativePortal* __this)
{
	for (const TWeakObjectPtr<AFortPlayerPawn>& PawnPtr : __this->TeleportingPawns)
	{
		if (PawnPtr.IsValid())
		{
			return true;
		}
	}

	return false;
}

void FortAthenaCreativePortal::LoadPlotForUser(AFortAthenaCreativePortal* __this, const FUniqueNetIdRepl& PlayerId, const UFortCreativeRealEstatePlotItem* PlotItem)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || !PlotItem || !PlayerId.IsValid())
	{
		return;
	}

	UFortLevelSaveComponent* SaveComponent = GetSaveComponent(__this);
	if (!SaveComponent)
	{
		UE_LOG(LogCreativePlots, Warning, TEXT("%s: LoadPlotForUser has no level save component on the linked volume"), *__this->GetName());
		return;
	}

	if (HasTeleportingPawns(__this))
	{
		TWeakObjectPtr<UFortCreativeRealEstatePlotItem> WeakPlotItemPtr;
		WeakPlotItemPtr = PlotItem;

		if (FTimerManager* TimerManager = FTimerManager::Get(__this))
		{
			FTimerHandle WaitHandle{};
			TimerManager->SetTimer(WaitHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, PlayerId, WeakPlotItemPtr]()
			{
				WaitForPlayerTeleportsAndPlotLoadComplete(__this, PlayerId, WeakPlotItemPtr);
			}), 0.1f, false);
		}

		return;
	}

	__this->SetOwningPlayer(PlayerId);
	__this->bUserInitiatedLoad = true;

	if (!__this->StartPlotLoadHandle.IsValid())
	{
		__this->StartPlotLoadHandle = SaveComponent->OnStartPlotLoadForUser.AddWeakLambda(__this, [__this](const FAsyncTaskResult& Result)
		{
			__this->StartedPlotLoadForUser(Result);
		});
	}

	UE_LOG(LogCreativePlots, Log, TEXT("%s: loading plot %s"), *__this->GetName(), *PlotItem->InstanceID);

	FortLevelSaveComponent::LoadPlotForUser(SaveComponent, PlayerId, PlotItem);
}

void FortAthenaCreativePortal::LoadPlotForUserMnemoic(AFortAthenaCreativePortal* __this, FUniqueNetIdRepl& PlayerId, const FString& InMnemonic, bool bCalledByModerator)
{
	if (!__this->HasAuthority() || InMnemonic.Num() < 1)
	{
		return;
	}

	UFortLevelSaveComponent* SaveComponent = GetSaveComponent(__this);
	if (!SaveComponent)
	{
		UE_LOG(LogCreativePlots, Warning, TEXT("%s: LoadPlotForUserFromMnemonic has no level save component on the linked volume"), *GetNameSafe(__this));
		return;
	}

	if (!__this->OwningPlayer.IsValid())
	{
		__this->bIsPublishedPortal = true;
	}
}

void FortAthenaCreativePortal::WaitForPlayerTeleportsAndPlotLoadComplete(AFortAthenaCreativePortal* __this, const FUniqueNetIdRepl& PlayerId, TWeakObjectPtr<UFortCreativeRealEstatePlotItem> WeakPlotItemPtr)
{
	const UFortCreativeRealEstatePlotItem* PlotItem = WeakPlotItemPtr.Get();
	if (!PlotItem)
	{
		return;
	}

	LoadPlotForUser(__this, PlayerId, PlotItem);
}

void FortAthenaCreativePortal::RemoveTeleportingPawn(AFortAthenaCreativePortal* __this, const AFortPlayerPawn* PlayerPawn)
{
	for (int32 i = __this->TeleportingPawns.Num() - 1; i >= 0; i--)
	{
		AFortPlayerPawn* TeleportingPawn = __this->TeleportingPawns[i].Get();
		if (!TeleportingPawn || TeleportingPawn == PlayerPawn)
		{
			__this->TeleportingPawns.Remove(i);
		}
	}
}

void FortAthenaCreativePortal::FinishPlayerTeleport(AFortAthenaCreativePortal* __this, AFortPlayerStartCreative* PlayerStart, TWeakObjectPtr<AFortPlayerPawn> WeakPawnPtr, bool bTeleportedToIslandStart, int32 RetryCount)
{
	AFortPlayerPawn* PlayerPawn = WeakPawnPtr.Get();
	if (!PlayerPawn)
	{
		RemoveTeleportingPawn(__this, nullptr);
		return;
	}

	AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(PlayerPawn->PlayerState);
	if (!PlayerState || !PlayerState->RespawnData.bRespawnDataAvailable)
	{
		if (PlayerState && IsValid(PlayerStart))
		{
			PlayerStart->RemoveClaim(PlayerState->UniqueId);
		}

		RemoveTeleportingPawn(__this, PlayerPawn);
		return;
	}

	PlayerState->RespawnData.bServerIsReady = true;
	if (!PlayerState->RespawnData.bClientIsReady && RetryCount < 100)
	{
		if (FTimerManager* TimerManager = FTimerManager::Get(__this))
		{
			FTimerHandle RetryHandle{};
			TimerManager->SetTimer(RetryHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, PlayerStart, WeakPawnPtr, bTeleportedToIslandStart, RetryCount]()
			{
				FinishPlayerTeleport(__this, PlayerStart, WeakPawnPtr, bTeleportedToIslandStart, RetryCount + 1);
			}), 0.1f, false);
			return;
		}
	}

	const FVector SpawnLocation = PlayerState->RespawnData.RespawnLocation;
	const FRotator TeleportRotation = PlayerState->RespawnData.RespawnRotation;
	PlayerState->RespawnData.bRespawnDataAvailable = false;
	PlayerState->RespawnData.bClientIsReady = false;
	PlayerState->RespawnData.bServerIsReady = false;

	PlayerPawn->K2_TeleportTo(SpawnLocation, TeleportRotation);

	if (AFortPlayerControllerAthena* PlayerController = Cast<AFortPlayerControllerAthena>(PlayerPawn->Controller))
	{
		PlayerController->bPlayerIsWaiting = false;
		PlayerController->SetControlRotation(TeleportRotation);
	}

	if (IsValid(PlayerStart))
	{
		PlayerStart->RemoveClaim(PlayerState->UniqueId);
	}

	//RemoveTeleportingPawn(__this, PlayerPawn);
	__this->CheckMinigameOnTeleportComplete(PlayerPawn, bTeleportedToIslandStart);
}

void FortAthenaCreativePortal::TeleportPlayer(AFortAthenaCreativePortal* __this, AFortPlayerPawn* PlayerPawn, const FRotator& TeleportRotation)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || !PlayerPawn)
	{
		return;
	}

	AFortPlayerControllerAthena* PlayerController = Cast<AFortPlayerControllerAthena>(PlayerPawn->Controller);
	if (!PlayerController)
	{
		return;
	}

	const FVector SpawnLocation = __this->TeleportLocation;
	const bool bTeleportedToIslandStart = __this->bTeleportLocationIsIslandStart;

	TWeakObjectPtr<AFortPlayerPawn> WeakPawnPtr;
	WeakPawnPtr = PlayerPawn;
	__this->TeleportingPawns.Add(WeakPawnPtr);

	const FVector PawnLocation = PlayerPawn->K2_GetActorLocation();
	const float DeltaX = SpawnLocation.X - PawnLocation.X;
	const float DeltaY = SpawnLocation.Y - PawnLocation.Y;

	if (DeltaX * DeltaX + DeltaY * DeltaY <= __this->MaxInstantTeleportDistance * __this->MaxInstantTeleportDistance)
	{
		PlayerPawn->K2_TeleportTo(SpawnLocation, TeleportRotation);
		PlayerController->SetControlRotation(TeleportRotation);
		RemoveTeleportingPawn(__this, PlayerPawn);
		__this->CheckMinigameOnTeleportComplete(PlayerPawn, bTeleportedToIslandStart);
		return;
	}

	if (AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(PlayerController->PlayerState))
	{
		PlayerState->RespawnData.bRespawnDataAvailable = true;
		PlayerState->RespawnData.bClientIsReady = false;
		PlayerState->RespawnData.bServerIsReady = false;
		PlayerState->RespawnData.RespawnLocation = SpawnLocation;
		PlayerState->RespawnData.RespawnRotation = TeleportRotation;
		PlayerState->RespawnData.RespawnCameraDistance = 0.0f;
	}

	PlayerController->ClientStartRespawnPreparation(SpawnLocation, TeleportRotation, 0.0f, FName(L"CreativePortal", EFindName::FNAME_Add), __this->TeleportingPlayersText);
	PlayerController->bPlayerIsWaiting = true;

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		FTimerHandle FinishTeleportTimerHandle{};
		TimerManager->SetTimer(FinishTeleportTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, WeakPawnPtr, bTeleportedToIslandStart]()
			{
				FinishPlayerTeleport(__this, nullptr, WeakPawnPtr, bTeleportedToIslandStart, 0);
			}), 0.1f, false);
	}
}

void FortAthenaCreativePortal::TeleportPlayerToLinkedVolume(AFortAthenaCreativePortal* __this, AFortPlayerPawn* PlayerPawn, bool bUseSpawnTags)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || !PlayerPawn || !__this->LinkedVolume)
	{
		return;
	}

	AFortPlayerControllerAthena* PlayerController = Cast<AFortPlayerControllerAthena>(PlayerPawn->Controller);
	if (!PlayerController)
	{
		return;
	}

	FVector SpawnLocation = __this->TeleportLocation;
	FRotator TeleportRotation = PlayerPawn->K2_GetActorRotation();
	bool bTeleportedToIslandStart = __this->bTeleportLocationIsIslandStart;
	AFortPlayerStartCreative* ChosenStart = nullptr;

	if (bUseSpawnTags)
	{
		AFortMinigame* Minigame = AFortVolumeManager::GetMinigameForVolume(__this->LinkedVolume);
		AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(PlayerController->PlayerState);
		bool bWantsRespawnOnGround = false;

		if (Minigame && PlayerState && Minigame->DetermineSpawnLocation(PlayerState, &SpawnLocation, &TeleportRotation, &bWantsRespawnOnGround))
		{
			bTeleportedToIslandStart = true;
		}
		else
		{
			SpawnLocation = __this->TeleportLocation;
			TeleportRotation = PlayerPawn->K2_GetActorRotation();

			FFortGlobalGameplayTags* GameplayTags = UFortGlobals::GameplayTags();

			AFortPlayerStartCreative* IslandStart = nullptr;
			AFortPlayerStartCreative* SpawnTagStart = nullptr;
			AFortPlayerStartCreative* DockTagStart = nullptr;

			for (TActorIterator<AFortPlayerStartCreative> It(__this->GetWorld()); It; ++It)
			{
				AFortPlayerStartCreative* PlayerStart = *It;
				if (!IsValid(PlayerStart) || PlayerStart->GetLinkedVolume() != __this->LinkedVolume || !PlayerStart->CanClaim(PlayerController, false, false))
				{
					continue;
				}

				if (PlayerStart->bUseAsIslandStart)
				{
					IslandStart = PlayerStart;
					break;
				}

				if (!SpawnTagStart && PlayerStart->PlayerStartTags.HasTag(GameplayTags->CreativeIslandSpawnTag()))
				{
					SpawnTagStart = PlayerStart;
				}
				else if (!DockTagStart && PlayerStart->PlayerStartTags.HasTag(GameplayTags->PlaygroundIslandDockTag()))
				{
					DockTagStart = PlayerStart;
				}
			}

			ChosenStart = IslandStart ? IslandStart : (SpawnTagStart ? SpawnTagStart : DockTagStart);
			if (ChosenStart)
			{
				ChosenStart->Claim(Cast<AFortPlayerState>(PlayerController->PlayerState));

				SpawnLocation = ChosenStart->K2_GetActorLocation();
				TeleportRotation = ChosenStart->K2_GetActorRotation();
				bTeleportedToIslandStart = ChosenStart->bUseAsIslandStart;
			}
			else
			{
				UE_LOG(LogCreativePlots, Warning, TEXT("%s: no spawn location in %s, using the portal's TeleportLocation"), *GetNameSafe(__this), *GetNameSafe(__this->LinkedVolume));
			}
		}
	}

	TWeakObjectPtr<AFortPlayerPawn> WeakPawnPtr;
	WeakPawnPtr = PlayerPawn;
	__this->TeleportingPawns.Add(WeakPawnPtr);

	const FVector PawnLocation = PlayerPawn->K2_GetActorLocation();
	const float DeltaX = SpawnLocation.X - PawnLocation.X;
	const float DeltaY = SpawnLocation.Y - PawnLocation.Y;

	if (DeltaX * DeltaX + DeltaY * DeltaY <= __this->MaxInstantTeleportDistance * __this->MaxInstantTeleportDistance)
	{
		PlayerPawn->K2_TeleportTo(SpawnLocation, TeleportRotation);
		PlayerController->SetControlRotation(TeleportRotation);
		RemoveTeleportingPawn(__this, PlayerPawn);

		if (IsValid(ChosenStart))
		{
			ChosenStart->RemoveClaim(PlayerController->PlayerState->UniqueId);
		}

		__this->CheckMinigameOnTeleportComplete(PlayerPawn, bTeleportedToIslandStart);
		return;
	}

	if (AFortPlayerStateAthena* PlayerState = Cast<AFortPlayerStateAthena>(PlayerController->PlayerState))
	{
		PlayerState->RespawnData.bRespawnDataAvailable = true;
		PlayerState->RespawnData.bClientIsReady = false;
		PlayerState->RespawnData.bServerIsReady = false;
		PlayerState->RespawnData.RespawnLocation = SpawnLocation;
		PlayerState->RespawnData.RespawnRotation = TeleportRotation;
		PlayerState->RespawnData.RespawnCameraDistance = 0.0f;
	}

	PlayerController->ClientStartRespawnPreparation(SpawnLocation, TeleportRotation, 0.0f, FName(L"CreativePortal", EFindName::FNAME_Add), __this->TeleportingPlayersText);
	PlayerController->bPlayerIsWaiting = true;

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		FTimerHandle FinishTeleportTimerHandle{};
		TimerManager->SetTimer(FinishTeleportTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this, ChosenStart, WeakPawnPtr, bTeleportedToIslandStart]()
			{
				FinishPlayerTeleport(__this, ChosenStart, WeakPawnPtr, bTeleportedToIslandStart, 0);
			}), 0.1f, false);
	}
}

DEFINE_FUNCTION(FortAthenaCreativePortal::execTeleportPlayer)
{
	P_GET_OBJECT(AFortPlayerPawn, PlayerPawn);
	P_GET_STRUCT_REF(FRotator, TeleportRotation);
	P_FINISH;
	P_NATIVE_BEGIN;
	FortAthenaCreativePortal::TeleportPlayer(Cast<AFortAthenaCreativePortal>(Context), PlayerPawn, TeleportRotation);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAthenaCreativePortal::execTeleportPlayerToLinkedVolume)
{
	P_GET_OBJECT(AFortPlayerPawn, PlayerPawn);
	P_GET_UBOOL(bUseSpawnTags);
	P_FINISH;
	P_NATIVE_BEGIN;
	FortAthenaCreativePortal::TeleportPlayerToLinkedVolume(Cast<AFortAthenaCreativePortal>(Context), PlayerPawn, bUseSpawnTags);
	P_NATIVE_END;
}

void FortAthenaCreativePortal::LoadModule()
{
	FMemoryLibrary::ExecHook(AFortAthenaCreativePortal::StaticClass()->FindFunctionByName(FName(L"TeleportPlayer", EFindName::FNAME_Add)), execTeleportPlayer);
	FMemoryLibrary::ExecHook(AFortAthenaCreativePortal::StaticClass()->FindFunctionByName(FName(L"TeleportPlayerToLinkedVolume", EFindName::FNAME_Add)), execTeleportPlayerToLinkedVolume);
}