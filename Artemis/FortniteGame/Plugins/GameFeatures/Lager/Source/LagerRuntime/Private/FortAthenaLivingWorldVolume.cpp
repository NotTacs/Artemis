#include "pch.h"
#include "../Public/FortAthenaLivingWorldVolume.h"
#include "../Public/FortAthenaLivingWorldManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "FortniteGame/Source/FortniteGame/Public/FortGameModeZone.h"

void FortAthenaLivingWorldVolume::RecreateBrushComponent(AFortAthenaLivingWorldVolume* __this)
{
	if (__this->BrushComponent || !__this->Brush)
	{
		return;
	}

	/*AI CODE STARTS HERE*/
	const std::string VolumeName = __this->Name.ToString();
	const FVolumePlacement* Placement = nullptr;
	for (const FVolumePlacement& Entry : VolumePlacements)
	{
		if (VolumeName == Entry.VolumeName)
		{
			Placement = &Entry;
			break;
		}
	}

	if (!Placement)
	{
		return;
	}

	FVector Location{};
	if (Placement->PoiTag)
	{
		const FFortChallengeMapPoiData* PoiData = nullptr;
		for (auto& Data : UFortQuestIndicatorData::Get()->ChallengeMapPoiData)
		{
			if (Data.LocationTag.TagName.ToString() == Placement->PoiTag)
			{
				PoiData = &Data;
				break;
			}
		}

		if (!PoiData)
		{
			return;
		}

		Location = PoiData->WorldLocation;
	}

	Location.X += Placement->OffsetX;
	Location.Y += Placement->OffsetY;

	FHitResult Hit{};
	if (UKismetSystemLibrary::LineTraceSingle(__this, FVector{ Location.X, Location.Y, 100000.0f }, FVector{ Location.X, Location.Y, -100000.0f }, ETraceTypeQuery::TraceTypeQuery1, false, {}, EDrawDebugTrace::None, &Hit, true, {}, {}, 0.0f))
	{
		Location.Z = Hit.ImpactPoint.Z;
	}
	/*AI CODE ENDS HERE*/
	UBrushComponent* BrushComp = NewObject<UBrushComponent>(__this);
	__this->BrushComponent = BrushComp;
	BrushComp->AlwaysLoadOnClient = false;
	BrushComp->AlwaysLoadOnServer = true;

	BrushComp->SetCollisionProfileName(FName(L"NoCollision", EFindName::FNAME_Find), true);
	BrushComp->SetGenerateOverlapEvents(false);

	BrushComp->Brush = __this->Brush;
	__this->SetRootComponent(BrushComp);

	BrushComp->K2_SetWorldLocationAndRotation(Location, {}, false, nullptr, true);
	BrushComp->SetWorldScale3D(FVector{ Placement->HalfExtent / 100.0f, Placement->HalfExtent / 100.0f, 100.0f });
	BrushComp->BuildSimpleBrushCollision();

	FMemoryLibrary::Set<FBoxSphereBounds>(BrushComp, 0x100, __this->Brush->Bounds);

	BrushComp->RegisterComponent();
}

void FortAthenaLivingWorldVolume::RunEQS(AFortAthenaLivingWorldVolume* __this)
{
	if (!__this->bIsEnabled || !__this->EnvironmentQuery || __this->EQSRequestID != INDEX_NONE)
	{
		return;
	}

	FEnvQueryRequest QueryRequest(__this->EnvironmentQuery, __this);

	bool bHasGridParam = false;
	static const FName GridSizeParamName = UKismetStringLibrary::Conv_StringToName(L"SimpleGrid.GridSize");

	for (const FAIDynamicParam& QueryParam : __this->QueryConfig)
	{
		if (QueryParam.ParamName == GridSizeParamName)
		{
			bHasGridParam = true;
		}
		QueryRequest.SetFloatParam(QueryParam.ParamName, QueryParam.Value);
	}

	if (!bHasGridParam && __this->BrushComponent)
	{
		const FBoxSphereBounds& Bounds = *reinterpret_cast<FBoxSphereBounds*>(__int64(__this->BrushComponent) + 0x100);

		FEnvNamedValue NamedParam{};
		NamedParam.ParamName = GridSizeParamName;
		NamedParam.Value = max(Bounds.BoxExtent.X, Bounds.BoxExtent.Y);
		QueryRequest.SetNamedParam(NamedParam);
	}

	const FQueryFinishedSignature QueryFinishedDelegate = FQueryFinishedSignature::CreateWeakLambda(__this, [__this](TSharedPtr<FEnvQueryResult> Result)
	{
			OnEnvQueryFinished(__this, Result);
	});
	__this->EQSRequestID = QueryRequest.Execute(EEnvQueryRunMode::AllMatching, QueryFinishedDelegate);
}

void FortAthenaLivingWorldVolume::RefreshEQSConfig(AFortAthenaLivingWorldVolume* __this)
{
	FTimerManager* TimerManager = FTimerManager::Get(__this);
	if (!TimerManager)
	{
		return;
	}

	TimerManager->ClearTimer(__this->RunEQSTimerHandle);

	const float RefreshInterval = UFortScalableFloatUtils::GetValueAtLevel(__this->EQSRefreshInterval, 0);
	if (RefreshInterval > 0.0f)
	{
		TimerManager->SetTimer(__this->RunEQSTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this]()
		{
			RunEQS(__this);
		}), RefreshInterval, true);
	}
}

void FortAthenaLivingWorldVolume::StartEQS(AFortAthenaLivingWorldVolume* __this)
{
	if (UNavigationSystemV1::IsNavigationBeingBuilt(__this)) /*SCUFFIUM*/
	{
		if (FTimerManager* TimerManager = FTimerManager::Get(__this))
		{
			TimerManager->SetTimer(__this->RunEQSTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this]()
			{
				StartEQS(__this);
			}), 1.0f, false);
		}
		return;
	}

	RunEQS(__this);
	RefreshEQSConfig(__this);
}

void FortAthenaLivingWorldVolume::OnEnvQueryFinished(AFortAthenaLivingWorldVolume* __this, const TSharedPtr<FEnvQueryResult>& Result)
{
	__this->EQSRequestID = INDEX_NONE;

	if (!__this->bIsEnabled || !Result.IsValid())
	{
		return;
	}

	TArray<FVector> Locations;
	Result.Get()->GetAllAsLocations(Locations);

	const FVector ActorLocation = __this->K2_GetActorLocation();
	__this->EnvironmentQueryResults.Free();
	__this->EnvironmentQueryResults = Locations;
	for (int32 LocationIndex = 0; LocationIndex < Locations.Num(); LocationIndex++)
	{
		const float DistanceSqr = FVector::DistSquared2D(ActorLocation, Locations[LocationIndex]);
		if (DistanceSqr > __this->PointProviderMaxRadiusSqr)
		{
			__this->PointProviderMaxRadiusSqr = DistanceSqr;
		}
	}

	__this->CachedSafeZoneFilteredResultsRadiusSqr = 0.0f;
	__this->CachedNextSafeZoneFilteredResultsRadiusSqr = 0.0f;
	__this->CachedActorDensityFilteredResultsExpireTime = 0.0f;

	if (Locations.Num() <= 0)
	{
		UE_LOG(LogLivingWorldManager, Log, TEXT("AFortAthenaLivingWorldVolume::OnEnvQueryFinished (%s) No point computed with the EQS query, disabling volume"), *__this->GetName());
		DisablePointProvider(__this);
		return;
	}

	UFortAthenaLivingWorldManager* CachedLivingWorldManager = __this->CachedLivingWorldManager;
	if (!CachedLivingWorldManager)
	{
		return;
	}

	__this->ClusteredEnvironmentQueryResults.Free();
	FortAthenaLivingWorldManager::ClusterPoints(CachedLivingWorldManager, __this->EnvironmentQueryResults, __this->ClusteredEnvironmentQueryResults);

	if (!__this->bIsRegistered)
	{
		__this->bIsRegistered = true;
		FortAthenaLivingWorldManager::RegisterPointProvider(CachedLivingWorldManager, __this);
		__this->OnPointProviderRegistered.Broadcast(__this);
	}
}

void FortAthenaLivingWorldVolume::EnablePointProvider(AFortAthenaLivingWorldVolume* __this)
{
	if (__this->bIsEnabled || !__this->HasAuthority())
	{
		return;
	}

	__this->bIsEnabled = true;

	RecreateBrushComponent(__this);

	if (!__this->CachedLivingWorldManager && __this->CachedGameState)
	{
		__this->CachedLivingWorldManager = Cast<UFortAthenaLivingWorldManager>(__this->CachedGameState->GetComponentByClass(UFortAthenaLivingWorldManager::StaticClass()));
	}

	if (__this->SpawnLimiter.Behavior == ELivingWorldPointProviderSpawnLimiterBehavior::Lifetime && __this->SpawnLimiter.bResetLimitWhenEnabling)
	{
		__this->SpawnLimiter.CurrentNumberOfSpawn = 0;
	}

	StartEQS(__this);
}

void FortAthenaLivingWorldVolume::DisablePointProvider(AFortAthenaLivingWorldVolume* __this)
{
	if (!__this->bIsEnabled)
	{
		return;
	}

	__this->bIsEnabled = false;

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		TimerManager->ClearTimer(__this->RunEQSTimerHandle);
	}

	if (__this->EQSRequestID != INDEX_NONE)
	{
		if (UEnvQueryManager* EnvQueryManager = UEnvQueryManager::GetCurrent(__this))
		{
			EnvQueryManager->RemoveAllQueriesByQuerier(__this);
		}
		__this->EQSRequestID = INDEX_NONE;
	}


	if (__this->bIsRegistered && __this->CachedLivingWorldManager)
	{
		__this->bIsRegistered = false;
		FortAthenaLivingWorldManager::UnregisterPointProvider(__this->CachedLivingWorldManager, __this);
	}
}

void FortAthenaLivingWorldPointProviderInterface::EnablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this)
{
	AFortAthenaLivingWorldVolume* Volume = Cast<AFortAthenaLivingWorldVolume>(__this->_getUObject());
	FortAthenaLivingWorldVolume::EnablePointProvider(Volume);
}

void FortAthenaLivingWorldPointProviderInterface::DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this)
{
	AFortAthenaLivingWorldVolume* Volume = Cast<AFortAthenaLivingWorldVolume>(__this->_getUObject());
	FortAthenaLivingWorldVolume::DisablePointProvider(Volume);
}

void FortAthenaLivingWorldVolume::OnWorldFinishedInitialization(AFortAthenaLivingWorldVolume* __this, const FGameplayTagContainer& ContextTags)
{
	static void (*AFortAthenaLivingWorldVolume__OnWorldFinishedInitialization)(AFortAthenaLivingWorldVolume* __this, const FGameplayTagContainer* ContextTags) = decltype(AFortAthenaLivingWorldVolume__OnWorldFinishedInitialization)(InSDKUtils::GetImageBase() + 0x536f0cc);
	AFortAthenaLivingWorldVolume__OnWorldFinishedInitialization(__this, &ContextTags);
}

void FortAthenaLivingWorldVolume::BeginPlay(AFortAthenaLivingWorldVolume* __this)
{
	Originals::BeginPlay(__this);

	UWorld* World = __this->GetWorld();
	if (!World || !__this->HasAuthority())
	{
		return;
	}

	AFortGameStateAthena* GameState = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	__this->CachedGameState = GameState;
	__this->CachedLivingWorldManager = GameState ? Cast<UFortAthenaLivingWorldManager>(GameState->GetComponentByClass(UFortAthenaLivingWorldManager::StaticClass())) : nullptr;;

	if (!__this->bStartEnabled || !GameState)
	{
		return;
	}

	if (GameState->bPlaylistDataIsLoaded)
	{
		if (AFortGameModeZone* GameMode = Cast<AFortGameModeZone>(World->AuthorityGameMode))
		{
			__this->OnWorldInitPostDataLoadDelegateHandle = FortGameModeZone::RegisterOrCallWorldPostDataLoad(GameMode, TDelegate<void(const FGameplayTagContainer&)>::CreateWeakLambda(__this, [__this](const FGameplayTagContainer& ContextTags)
			{
				OnWorldFinishedInitialization(__this, ContextTags);
			}));
		}
	}
	else
	{
		GameState->OnCurrentPlaylistLoaded.AddUnique(__this, FName(L"OnCurrentPlaylistLoaded", EFindName::FNAME_Add));
	}
}

void FortAthenaLivingWorldVolume::EndPlay(AFortAthenaLivingWorldVolume* __this, int32 EndPlayReason)
{
	UWorld* World = __this->GetWorld();
	AFortGameModeZone* GameMode = World ? Cast<AFortGameModeZone>(World->AuthorityGameMode) : nullptr;
	if (GameMode)
	{
		FortGameModeZone::UnregisterWorldPostDataLoad(GameMode, __this->OnWorldInitPostDataLoadDelegateHandle);
	}
	__this->OnWorldInitPostDataLoadDelegateHandle.Reset();

	if (__this->CachedGameState)
	{
		__this->CachedGameState->OnCurrentPlaylistLoaded.RemoveAll(__this);
	}

	DisablePointProvider(__this);
	Originals::EndPlay(__this, EndPlayReason);
}

void FortAthenaLivingWorldPointProviderInterface::LoadModule()
{
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaLivingWorldVolume::GetDefaultObj())->VTable, 0xA, EnablePointProvider);
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaLivingWorldVolume::GetDefaultObj())->VTable, 0xB, DisablePointProvider);
}

void FortAthenaLivingWorldVolume::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortAthenaLivingWorldVolume::GetDefaultObj()->VTable, 0x6F, BeginPlay, Originals::BeginPlay);
	FMemoryLibrary::VFTHook(AFortAthenaLivingWorldVolume::GetDefaultObj()->VTable, 0x70, EndPlay, Originals::EndPlay);
}
