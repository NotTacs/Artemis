#include "pch.h"
#include "../Public/FortAthenaLivingWorldManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "../Public/FortAthenaLivingWorldVolume.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"
#include "FortniteGame/Source/FortniteGame/Public/FortGameModeZone.h"
#include <algorithm>

float LivingWorldManagerCVars::SpawnRequestPendingForEQSResultTimeOut = *reinterpret_cast<float*>(InSDKUtils::GetImageBase() + 0xb1a27e4);

FFortAthenaLivingWorldPointProviderFilterRules FortAthenaLivingWorldManager::MakeFilterRules(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEvent* Event, const UFortAthenaLivingWorldEventData* EventData, int32 FirstActorIndex, int32 ActorCount)
{
	FFortAthenaLivingWorldPointProviderFilterRules FilterRules{};
	FilterRules.TagDensityConditions = Event->TagDensityConditions.GetDataPtr();
	FilterRules.TagDensityConditionsNum = Event->TagDensityConditions.Num();
	FilterRules.ExpectedSpawnCount = ActorCount;

	const int32 LastActorIndex = (std::min)(FirstActorIndex + ActorCount, EventData->ActorDescriptions.Num());
	for (int32 ActorIndex = FirstActorIndex; ActorIndex < LastActorIndex; ActorIndex++)
	{
		const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription = EventData->ActorDescriptions[ActorIndex];
		FilterRules.DensityCostOfEvent += ActorDescription.ActorDensityValue.GetValueAtLevel(0.0f);
		FilterRules.DensityComputationRange = (std::max)(FilterRules.DensityComputationRange, GetDensityComputationRange(__this, ActorDescription));
	}

	FilterRules.MaxActorDensity = Event->MaxActorDensityOverride >= 0.0f ? Event->MaxActorDensityOverride : __this->CachedConfig->MaxActorDensity.GetValueAtLevel(0.0f);
	FilterRules.MinDistanceToPlayer = Event->MinDistanceToPlayer;
	FilterRules.MaxDistanceToPlayer = Event->MaxDistanceToPlayer;
	FilterRules.bCanSpawnWithoutMatchingPlayerDistance = Event->bCanSpawnWithoutMatchingPlayerDistance;
	FilterRules.bOnlyPointsInSafeZone = Event->bOnlyInSafeZone;
	FilterRules.bOnlyPointsInNextSafeZone = Event->bOnlyInNextSafeZone;
	FilterRules.bOnlyPointInNextSafeZoneIfStormShrinking = Event->bOnlyInNextSafeZoneIfStormShrinking;
	FilterRules.bCheckForActorDensity = Event->bCheckForActorDensity;
	return FilterRules;
}

TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> FortAthenaLivingWorldManager::GetRandomPointProvider(const FLivingWorldEventRuntimeData* EventRuntimeData, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules)
{
	const FGameplayTagQuery* ProviderQuery = nullptr;
	if (EventRuntimeData->TotalPointProviderWeight > 0.0f)
	{
		const float RandomWeight = FMath::FRand() * EventRuntimeData->TotalPointProviderWeight;
		float CurrentWeight = 0.0f;
		for (int32 EntryIndex = 0; EntryIndex < EventRuntimeData->ProviderFiltersEntries.Num(); EntryIndex++)
		{
			const FPointProviderFilterEntry& ProviderEntry = EventRuntimeData->ProviderFiltersEntries[EntryIndex];
			CurrentWeight += ProviderEntry.Weight.GetValueAtLevel(0.0f);
			if (RandomWeight <= CurrentWeight)
			{
				ProviderQuery = &ProviderEntry.ProviderFiltersTagQuery;
				break;
			}
		}
	}

	std::vector<TScriptInterface<IFortAthenaLivingWorldPointProviderInterface>> ValidPointProviders;
	for (int32 ProviderIndex = 0; ProviderIndex < EventRuntimeData->MatchingPointProviders.Num(); ProviderIndex++)
	{
		const TScriptInterface<IFortAthenaLivingWorldPointProviderInterface>& PointProvider = EventRuntimeData->MatchingPointProviders[ProviderIndex];
		if (!PointProvider.ObjectPointer || !PointProvider.InterfacePointer || !IsValid(PointProvider.ObjectPointer))
		{
			continue;
		}

		if (ProviderQuery && ProviderQuery->QueryTokenStream.Num() > 0)
		{
			FGameplayTagContainer FiltersTags{};
			PointProvider->GetFiltersTags(FiltersTags);
			const bool bMatchesQuery = ProviderQuery->Matches(FiltersTags);

			if (!bMatchesQuery)
			{
				continue;
			}
		}

		if (PointProvider->IsEnabled(FilterRules))
		{
			ValidPointProviders.push_back(PointProvider);
		}
	}

	TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> Result{};
	if (!ValidPointProviders.empty())
	{
		Result = ValidPointProviders[FMath::RandHelper(static_cast<int32>(ValidPointProviders.size()))];
	}

	return Result;
}

void FortAthenaLivingWorldManager::GenerateEvents(UFortAthenaLivingWorldManager* __this)
{
	UFortAthenaLivingWorldConfigData* Config = __this->CachedConfig;
	if (static_cast<int32>(Config->MaxActorCount.GetValueAtLevel(0.0f)) - __this->GetTotalActorCount() <= 0)
	{
		return;
	}

	UDataTable* CategoryTable = Config->CategoryTable.LoadSynchronus();
	if (!CategoryTable)
	{
		return;
	}

	TArray<FFortAthenaLivingWorldCategory*> Categories;
	CategoryTable->GetAllRows(TEXT("UFortAthenaLivingWorldManager::GenerateEvents"), Categories);

	TArray<const FFortAthenaLivingWorldCategory*> ActiveCategories;
	for (const auto& Category : Categories)
	{
		if (Category && Category->IsActive(__this->CachedPlaylistContextTags) && __this->FindOrCreateCategoryRuntimeData(Category)->CurrentEventTable)
		{
			ActiveCategories.Add(Category);
		}
	}

	ActiveCategories.Sort([](const FFortAthenaLivingWorldCategory& A, const FFortAthenaLivingWorldCategory& B)
	{
		return A.Priority > B.Priority;
	});

	for (const FFortAthenaLivingWorldCategory* Category : ActiveCategories)
	{
		ProcessCategory(__this, Category);
	}
}

void FortAthenaLivingWorldManager::ProcessCategory(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldCategory* Category)
{
	UDataTable* EventTable = __this->FindOrCreateCategoryRuntimeData(Category)->CurrentEventTable;
	if (!EventTable)
	{
		return;
	}

	const int32 RemainingBudget = __this->ComputeCategoryRemainingBudget(Category);
	if (RemainingBudget > 0)
	{
		GenerateEventRequests(__this, nullptr, Category, EventTable, RemainingBudget);
	}
}

void FortAthenaLivingWorldManager::ComputeActiveEvents(UFortAthenaLivingWorldManager* __this, const UDataTable* EventTable, TArray<const FFortAthenaLivingWorldEvent*>& ActiveEvents, float& ActiveEventsTotalWeight, UFortAthenaLivingWorldEncounterInstance* EncounterInstance)
{
	if (!EventTable || !__this->CachedWorld)
	{
		return;
	}

	TArray<FFortAthenaLivingWorldEvent*> Events;
	EventTable->GetAllRows<FFortAthenaLivingWorldEvent>(TEXT("UFortAthenaLivingWorldManager::GetActiveEvents"), Events);

	AFortGameStateAthena* FortGameStateAthena = Cast<AFortGameStateAthena>(__this->CachedWorld->GameState);
	const EAthenaGamePhaseStep GamePhaseStep = FortGameStateAthena ? FortGameStateAthena->GamePhaseStep : EAthenaGamePhaseStep::None;
	const int32 SafeZonePhase = FortGameStateAthena ? FortGameStateAthena->SafeZonePhase : 0;
	const float CurrentTime = __this->CachedWorld->GetTimeSeconds();

	for (const FFortAthenaLivingWorldEvent* Event : Events)
	{
		if (!Event || !Event->IsActive(__this->CachedPlaylistContextTags))
		{
			continue;
		}

		const UFortAthenaLivingWorldEventData* EventData = FFortAssets::GetAsset<UFortAthenaLivingWorldEventData>(Event->EventData, true, true);
		if (!EventData || !EventData->AreRequirementsMet(__this->CachedWorld))
		{
			continue;
		}

		if (GamePhaseStep < Event->ActivationGamePhaseStep || SafeZonePhase < Event->ActivationSafeZoneIndex)
		{
			continue;
		}

		FLivingWorldEventRuntimeData* EventRuntimeData = __this->FindOrCreateEventRuntimeData(Event, EncounterInstance);
		if (EventRuntimeData->IsDeactivated)
		{
			continue;
		}


		if (EventRuntimeData->ActivationTime == -1.0f)
		{
			EventRuntimeData->ActivationTime = CurrentTime + FMath::FRandRange(Event->ActivationMinDelay, Event->ActivationMaxDelay);
		}

		if (CurrentTime < EventRuntimeData->ActivationTime)
		{
			continue;
		}

		ActiveEvents.Add(Event);
		ActiveEventsTotalWeight += Event->Weight;
	}
}

void FortAthenaLivingWorldManager::GenerateEventRequests(UFortAthenaLivingWorldManager* __this, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, const FFortAthenaLivingWorldCategory* Category, UDataTable* EventTable, int32 MaxSpawnCount)
{
	UWorld* World = __this->CachedWorld;
	AFortGameStateAthena* GameState = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	const EAthenaGamePhaseStep GamePhaseStep = GameState ? GameState->GamePhaseStep : EAthenaGamePhaseStep::None;
	const int32 SafeZonePhase = __this->GetSafeZonePhase();

	TArray<const FFortAthenaLivingWorldEvent*> ActiveEvents;
	float ActiveEventsTotalWeight = 0.0f;
	ComputeActiveEvents(__this, EventTable, ActiveEvents, ActiveEventsTotalWeight, EncounterInstance);

	FLivingWorldCategoryRuntimeData* CategoryRuntimeData = __this->FindOrCreateCategoryRuntimeData(Category);
	int32 RequestedActorCount = 0;

	if (ActiveEventsTotalWeight <= 0.0f)
	{
		return;
	}

	for (int32 Attempt = 0; Attempt < MaxSpawnCount; ++Attempt)
	{
		if (RequestedActorCount >= MaxSpawnCount || ActiveEvents.Num() <= 0)
		{
			break;
		}

		const float RandomWeight = FMath::FRand() * ActiveEventsTotalWeight;
		float AccumulatedWeight = 0.0f;
		const FFortAthenaLivingWorldEvent* ChosenEvent = nullptr;
		for (const FFortAthenaLivingWorldEvent* ActiveEvent : ActiveEvents)
		{
			if (!ActiveEvent || ActiveEvent->Weight <= 0.0f)
			{
				continue;
			}

			AccumulatedWeight += ActiveEvent->Weight;
			if (RandomWeight <= AccumulatedWeight)
			{
				ChosenEvent = ActiveEvent;
				break;
			}
		}

		if (!ChosenEvent)
		{
			continue;
		}

		UFortAthenaLivingWorldEventData* EventData = FFortAssets::GetAsset<UFortAthenaLivingWorldEventData>(ChosenEvent->EventData);
		FLivingWorldEventRuntimeData* EventRuntimeData = ChosenEvent ? __this->FindOrCreateEventRuntimeData(ChosenEvent, EncounterInstance) : nullptr;

		if (!EventData || !EventRuntimeData)
		{
			if (ChosenEvent)
			{
				ActiveEventsTotalWeight -= ChosenEvent->Weight;
			}
			ActiveEvents.RemoveSingle(ChosenEvent);
			continue;
		}

		const int32 EventBudget = FMath::Min(MaxSpawnCount - RequestedActorCount, __this->GetEventBudget(ChosenEvent, EventRuntimeData, SafeZonePhase));
		const int32 MinActorCount = FMath::Max(FMath::TruncToInt(EventData->MinActorCountToSpawn.GetValueAtLevel(0.0f)), 1);
		const int32 MaxActorCount = FMath::Max(FMath::TruncToInt(EventData->MaxActorCountToSpawn.GetValueAtLevel(0.0f)), MinActorCount);
		const int32 DesiredActorCount = FMath::RandRange(MinActorCount, MaxActorCount);
		const int32 ActorCount = FMath::Min3(DesiredActorCount, EventData->ActorDescriptions.Num(), EventBudget);

		if (MinActorCount > EventBudget || ActorCount <= 0)
		{
			ActiveEventsTotalWeight -= ChosenEvent->Weight;
			ActiveEvents.RemoveSingle(ChosenEvent);
			continue;
		}

		FFortAthenaLivingWorldPointProviderFilterRules FilterRules = MakeFilterRules(__this, ChosenEvent, EventData, 0, ActorCount);
		if (EncounterInstance && EncounterInstance->ActorDensityReservoir)
		{
			FilterRules.DensityCostOfEvent -= __this->ActorDensityGrid.GetActorDensityValue(EncounterInstance->ActorDensityReservoir);
		}

		TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> PointProvider = GetRandomPointProvider(EventRuntimeData, FilterRules);
		if (!PointProvider.ObjectPointer)
		{
			continue;
		}

		PointProvider->OnEventRequested();

		FLivingWorldEventRequest& EventRequest = __this->PendingEventRequests.AddDefaulted_GetRef();
		EventRequest.RequestData.Category = Category;
		EventRequest.RequestData.Event = ChosenEvent;
		EventRequest.RequestData.EventData = EventData;
		EventRequest.RequestData.EncounterInstance = EncounterInstance;
		EventRequest.RequestData.ActorCountToSpawn = ActorCount;
		EventRequest.RequestData.Id = ++RequestIdGenerator;
		EventRequest.PointProviders.Add(PointProvider);

		RequestedActorCount += ActorCount;
		EventRuntimeData->GameSpawnedCount += ActorCount;
		CategoryRuntimeData->GameSpawnedCount += ActorCount;
	}
}

int32 FortAthenaLivingWorldManager::GetTotalEncounterInstanceActorCount(UFortAthenaLivingWorldManager* __this, const UFortAthenaLivingWorldEncounterInstance* EncounterInstance)
{
	if (!EncounterInstance)
	{
		return 0;
	}

	int32 TotalActorCount = 0;
	for (const FLivingWorldEventInstance& EventInstance : __this->EventInstances)
	{
		if (EventInstance.RequestData.EncounterInstance == EncounterInstance)
		{
			TotalActorCount += EventInstance.InitialSpawnCount;
		}
	}

	for (const FLivingWorldEventRequest& EventRequest : __this->PendingEventRequests)
	{
		if (EventRequest.RequestData.EncounterInstance == EncounterInstance)
		{
			TotalActorCount += EventRequest.RequestData.ActorCountToSpawn;
		}
	}

	for (const FLivingWorldPendingEQSEventRequest& PendingEQSRequest : __this->PendingEQSRequests)
	{
		if (PendingEQSRequest.RequestData.EncounterInstance == EncounterInstance)
		{
			TotalActorCount += PendingEQSRequest.RequestData.ActorCountToSpawn;
		}
	}

	for (const FLivingWorldPendingActorSpawnEventRequest& PendingActorSpawnRequest : __this->PendingActorSpawnRequests)
	{
		if (PendingActorSpawnRequest.RequestData.EncounterInstance == EncounterInstance)
		{
			TotalActorCount += PendingActorSpawnRequest.RequestData.ActorCountToSpawn;
		}
	}

	if (__this->PendingEQSResultsRequest.IsSet() && __this->PendingEQSResultsRequest.GetValueRef().RequestData.EncounterInstance == EncounterInstance)
	{
		TotalActorCount += __this->PendingEQSResultsRequest.GetValueRef().RequestData.ActorCountToSpawn;
	}

	return TotalActorCount;
}

void FortAthenaLivingWorldManager::UpdateEncounterInstances(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->bToggleGenerateEvents)
	{
		return;
	}

	const float CurrentTime = __this->CachedWorld ? __this->CachedWorld->GetTimeSeconds() : 0.0f;

	for (UFortAthenaLivingWorldEncounterInstance* EncounterInstance : __this->RunningEncounterInstances)
	{
		if (!EncounterInstance || EncounterInstance->bIsPaused)
		{
			continue;
		}

		const UFortAthenaLivingWorldEncounter* Encounter = FFortAssets::GetAsset<UFortAthenaLivingWorldEncounter>(EncounterInstance->EncounterDefinition, true, true);
		if (!Encounter)
		{
			continue;
		}

		const float NextGenerationTime = EncounterInstance->LastGenerationTime + Encounter->IntervalBetweenEventGeneration.GetValueAtLevel(0.0f);
		const bool bCanGenerate = EncounterInstance->LastGenerationTime != 0.0f || EncounterInstance->RegisteredPointProviders.Num() > 0;
		if (CurrentTime <= NextGenerationTime || !bCanGenerate)
		{
			continue;
		}

		EncounterInstance->LastGenerationTime = CurrentTime;

		const FFortAthenaLivingWorldCategory* Category = EncounterInstance->Category;
		if (!Category || !Encounter->Stages.IsValidIndex(EncounterInstance->CurrentStageIndex))
		{
			continue;
		}

		const FFortAthenaLivingWorldEncounterStage& Stage = Encounter->Stages[EncounterInstance->CurrentStageIndex];
		const int32 StageRemainingCount = FMath::Max(FMath::TruncToInt(Stage.MaximumConcurrentNumberOfAI.GetValueAtLevel(0.0f)) - GetTotalEncounterInstanceActorCount(__this, EncounterInstance), 0);
		const int32 MaxSpawnCount = FMath::Min(StageRemainingCount, __this->ComputeCategoryRemainingBudget(Category));
		if (MaxSpawnCount <= 0)
		{
			continue;
		}

		GenerateEventRequests(__this, EncounterInstance, Category, FFortAssets::GetAsset<UDataTable>(Stage.EventTable, true, true), MaxSpawnCount);
	}
}

void FortAthenaLivingWorldManager::ProcessEventRequests(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->CachedConfig)
	{
		return;
	}

	const int32 RequestCount = FMath::Min(UFortScalableFloatUtils::GetValueAsInteger(__this->CachedConfig->MaxEventSpawnPerTick,0), __this->PendingEventRequests.Num());
	if (RequestCount <= 0)
	{
		return;
	}

	for (int32 RequestIndex = 0; RequestIndex < RequestCount; ++RequestIndex)
	{
		CreateSpawnRequestFromEventRequest(__this, __this->PendingEventRequests[RequestIndex]);
	}

	__this->PendingEventRequests.RemoveAt(0, RequestCount);
}

UClass* FortAthenaLivingWorldManager::ResolveSpawnerDataClass(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription)
{
	UClass* SpawnerDataClass = ActorDescription.SpawnerData.LoadSynchronus();
	if (SpawnerDataClass || ActorDescription.SpawnerDataTagQuery.QueryTokenStream.Num() <= 0)
	{
		return SpawnerDataClass;
	}

	std::vector<UClass*> MatchingSpawnerData;
	for (int32 SpawnerDataIndex = 0; SpawnerDataIndex < __this->LoadedSpawnerDataClass.Num(); SpawnerDataIndex++)
	{
		UClass* LoadedClass = __this->LoadedSpawnerDataClass[SpawnerDataIndex].Get();
		UFortAthenaSpawnerDataBase* SpawnerDataCDO = LoadedClass ? static_cast<UFortAthenaSpawnerDataBase*>(LoadedClass->DefaultObject) : nullptr;
		if (SpawnerDataCDO && (ActorDescription.SpawnerDataTagQuery.IsEmpty() || ActorDescription.SpawnerDataTagQuery.Matches(SpawnerDataCDO->DescriptorTag)))
		{
			MatchingSpawnerData.push_back(LoadedClass);
		}
	}

	return MatchingSpawnerData.empty() ? nullptr : MatchingSpawnerData[FMath::RandHelper(static_cast<int32>(MatchingSpawnerData.size()))];
}

bool FortAthenaLivingWorldManager::GetSpawnerDataCullDistance(UClass* SpawnerDataClass, float& OutNetCullDistance)
{
	if (!SpawnerDataClass || !SpawnerDataClass->IsSubclassOf(UFortAthenaAISpawnerData::StaticClass()))
	{
		return false;
	}

	UFortAthenaAISpawnerData* SpawnerData = static_cast<UFortAthenaAISpawnerData*>(SpawnerDataClass->DefaultObject);
	if (!SpawnerData)
	{
		return false;
	}

	UClass* GameplayComponentClass = SpawnerData->GameplayComponent.Get();
	UFortAthenaAISpawnerDataComponent_AIBotGameplay* GameplayComponent = GameplayComponentClass ? Cast<UFortAthenaAISpawnerDataComponent_AIBotGameplay>(GameplayComponentClass->DefaultObject) : nullptr;
	if (GameplayComponent && GameplayComponent->PawnCullDistance > 0.0f)
	{
		OutNetCullDistance = GameplayComponent->PawnCullDistance;
		return true;
	}

	UClass* SpawnParamsComponentClass = SpawnerData->SpawnParamsComponent.Get();
	UFortAthenaAISpawnerDataComponent_SpawnParams* SpawnParamsComponent = SpawnParamsComponentClass ? Cast<UFortAthenaAISpawnerDataComponent_SpawnParams>(SpawnParamsComponentClass->DefaultObject) : nullptr;
	UClass* PawnClass = SpawnParamsComponent ? SpawnParamsComponent->PawnClass.Get() : nullptr;
	APawn* DefaultPawn = PawnClass ? static_cast<APawn*>(PawnClass->DefaultObject) : nullptr;
	if (!DefaultPawn)
	{
		return false;
	}

	OutNetCullDistance = sqrtf(DefaultPawn->NetCullDistanceSquared);
	return true;
}

float FortAthenaLivingWorldManager::GetDensityComputationRange(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription)
{
	float DensityRange = ActorDescription.DensityComputationRangeOverride.GetValueAtLevel(0.0f);
	if (DensityRange < 0.0f && !GetSpawnerDataCullDistance(ResolveSpawnerDataClass(__this, ActorDescription), DensityRange))
	{
		DensityRange = 0.0f;
	}

	return DensityRange;
}

bool FortAthenaLivingWorldManager::GetDataToSpawnAndDensityRange(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription, UClass*& OutSpawnerDataClass, UClass*& OutActorTypeToSpawn, float& OutDensityRange)
{
	OutSpawnerDataClass = nullptr;
	OutActorTypeToSpawn = ActorDescription.ActorClass.LoadSynchronus();
	if (OutActorTypeToSpawn && OutActorTypeToSpawn->IsSubclassOf(AActor::StaticClass()))
	{
		OutDensityRange = FMath::Max(ActorDescription.DensityComputationRangeOverride.GetValueAtLevel(0.0f), 0.0f);
		return true;
	}

	OutActorTypeToSpawn = nullptr;
	OutSpawnerDataClass = ResolveSpawnerDataClass(__this, ActorDescription);
	if (!OutSpawnerDataClass || !OutSpawnerDataClass->IsSubclassOf(UFortAthenaSpawnerDataBase::StaticClass()))
	{
		return false;
	}

	OutDensityRange = ActorDescription.DensityComputationRangeOverride.GetValueAtLevel(0.0f);
	if (OutDensityRange < 0.0f && !GetSpawnerDataCullDistance(OutSpawnerDataClass, OutDensityRange))
	{
		OutDensityRange = 0.0f;
	}

	return true;
}

int32 FortAthenaLivingWorldManager::PreRegisterInDensityGridsAndUpdateEncounterDensityReservoir(UFortAthenaLivingWorldManager* __this, const FVector& Position, float DensityRange, float DensityValue, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDesc, TArray<FLivingWorldTagPreRegistration, TInlineAllocator<1>>& OutTagPreRegistrations)
{
	for (const FFortAthenaLivingWorldEventTagDensityRegistration& TagDensityRegistration : ActorDesc.TagDensityRegistrations)
	{
		if (FFortAthenaLivingWorldDensityGrid* TagDensityGrid = __this->TagDensityGrids.Find(TagDensityRegistration.Tag))
		{
			const float TagDensityValue = TagDensityRegistration.DensityValue.GetValueAtLevel(0.0f);
			const float TagDensityRange = TagDensityRegistration.Range.GetValueAtLevel(0.0f);

			FLivingWorldTagPreRegistration& TagPreRegistration = OutTagPreRegistrations.Emplace_GetRef();
			TagPreRegistration.Tag = TagDensityRegistration.Tag;
			TagPreRegistration.PreRegistrationHandle = TagDensityGrid->PreRegisterActor(Position, TagDensityRange, TagDensityValue);
		}
	}

	if (EncounterInstance && EncounterInstance->ActorDensityReservoir)
	{
		AActor* ActorDensityReservoir = EncounterInstance->ActorDensityReservoir;
		const float NewDensityValue = FMath::Max(__this->ActorDensityGrid.GetActorDensityValue(ActorDensityReservoir) - DensityValue, 0.0f);
		__this->ActorDensityGrid.UpdateActorDensityValue(ActorDensityReservoir, NewDensityValue);
	}

	return __this->ActorDensityGrid.PreRegisterActor(Position, DensityRange, DensityValue);
}

void FortAthenaLivingWorldManager::RemovePreRegistrationFromDensityGridAndUpdateDensityReservoir(UFortAthenaLivingWorldManager* __this, int32& IndexHandle, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, TArray<FLivingWorldTagPreRegistration, TInlineAllocator<1>>& TagPreRegistrations)
{
	if (EncounterInstance && EncounterInstance->ActorDensityReservoir)
	{
		AActor* ActorDensityReservoir = EncounterInstance->ActorDensityReservoir;
		const float PreRegistrationDensityValue = __this->ActorDensityGrid.GetPreRegistrationDensityValue(IndexHandle);
		if (PreRegistrationDensityValue != 0.0f)
		{
			const float NewDensityValue = FMath::Max(__this->ActorDensityGrid.GetActorDensityValue(ActorDensityReservoir) + PreRegistrationDensityValue, 0.0f);
			__this->ActorDensityGrid.UpdateActorDensityValue(ActorDensityReservoir, NewDensityValue);
		}
	}

	__this->ActorDensityGrid.UnregisterPreRegistration(IndexHandle);

	for (FLivingWorldTagPreRegistration& TagPreRegistration : TagPreRegistrations)
	{
		if (FFortAthenaLivingWorldDensityGrid* TagDensityGrid = __this->TagDensityGrids.Find(TagPreRegistration.Tag))
		{
			TagDensityGrid->UnregisterPreRegistration(TagPreRegistration.PreRegistrationHandle);
		}
	}
}

int32 FortAthenaLivingWorldManager::RequestSpawnToAISpawnerSystem(UFortAthenaLivingWorldManager* __this, UAthenaAISpawner* SpawnerSystem, const FVector& SpawnPosition, const FRotator& SpawnRotation, UClass* SpawnerDataClass)
{
	if (!SpawnerSystem || !SpawnerDataClass || !SpawnerDataClass->IsSubclassOf(UFortAthenaAISpawnerData::StaticClass()))
	{
		return INDEX_NONE;
	}

	UFortAthenaAISpawnerDataComponentList* ComponentList = UFortAthenaAISpawnerData::CreateComponentListFromClass(SpawnerDataClass, __this);
	if (!ComponentList)
	{
		return INDEX_NONE;
	}

	const FTransform SpawnTransform = UKismetMathLibrary::MakeTransform(SpawnPosition, SpawnRotation, FVector{ 1.0f, 1.0f, 1.0f });
	const TDelegate<void(AActor*, int32)> Callback = TDelegate<void(AActor*, int32)>::CreateWeakLambda(__this, [__this](AActor* SpawnedActor, int32 RequestID)
	{
		__this->OnActorSpawned(SpawnedActor, RequestID);
	});

	return SpawnerSystem->RequestSpawn(ComponentList, SpawnTransform, Callback);
}

UClass* FortAthenaLivingWorldManager::GetActorClassToSpawn(UClass* SpawnerDataClass, UClass* ActorTypeToSpawn)
{
	if (ActorTypeToSpawn)
	{
		return ActorTypeToSpawn;
	}

	UFortAthenaActorSpawnerData* ActorSpawnerData = SpawnerDataClass && SpawnerDataClass->IsSubclassOf(UFortAthenaActorSpawnerData::StaticClass()) ? static_cast<UFortAthenaActorSpawnerData*>(SpawnerDataClass->DefaultObject) : nullptr;
	return ActorSpawnerData ? ActorSpawnerData->ActorClass.Get() : nullptr;
}

bool FortAthenaLivingWorldManager::IsActorCandidateForDespawn(UFortAthenaLivingWorldManager* __this, AActor* Actor, const FFortAthenaLivingWorldEventDespawnCondition& DespawnCondition)
{
	if (!Actor || !DespawnCondition.bCanBeDespawned)
	{
		return false;
	}

	AFortGameStateAthena* GameState = __this->CachedWorld ? Cast<AFortGameStateAthena>(__this->CachedWorld->GameState) : nullptr;
	if (GameState)
	{
		const FVector ActorLocation = Actor->K2_GetActorLocation();
		bool bIsInStorm = false;
		if (AFortSafeZoneIndicator* SafeZoneIndicator = GameState->SafeZoneIndicator)
		{
			const FVector SafeZoneCenter = SafeZoneIndicator->K2_GetActorLocation();
			const float DeltaX = ActorLocation.X - SafeZoneCenter.X;
			const float DeltaY = ActorLocation.Y - SafeZoneCenter.Y;
			bIsInStorm = SafeZoneIndicator->Radius > 0.0f && DeltaX * DeltaX + DeltaY * DeltaY > SafeZoneIndicator->Radius * SafeZoneIndicator->Radius;
		}

		if (!DespawnCondition.bCanDespawnInTheStorm || !bIsInStorm)
		{
			if (GameState->GamePhaseStep < DespawnCondition.CanStartDespawningPhaseStep)
			{
				return false;
			}

			if (__this->GetSafeZonePhase() < DespawnCondition.CanStartDespawningSafeZonePhase)
			{
				return false;
			}
		}

		if (DespawnCondition.MinDistanceToPlayer > 0.0f)
		{
			const float SquaredRadius = FMath::Square(DespawnCondition.MinDistanceToPlayer);
			int32 NumberOfPlayerInRange = 0;
			TArray<FSimpleBVTreeElement> ScratchPad;
			__this->PlayerTracker.GetNumberOfPlayerPawnInRange(Actor->GetActorLocation(), DespawnCondition.MinDistanceToPlayer, MakeArrayView(&SquaredRadius, 1), MakeArrayView(&NumberOfPlayerInRange, 1), ScratchPad);
			if (NumberOfPlayerInRange > 0)
			{
				return false;
			}
		}
	}

	if (!DespawnCondition.bCanDespawnWhenInCombatWithPlayer)
	{
		AFortPawn* FortPawn = Cast<AFortPawn>(Actor);
		AAIController* AIController = FortPawn ? Cast<AAIController>(FortPawn->Controller) : nullptr;
		UAIPerceptionComponent* PerceptionComponent = AIController ? AIController->PerceptionComponent : nullptr;
		if (PerceptionComponent)
		{
			TArray<AActor*> HostileActors;
			PerceptionComponent->GetPerceivedHostileActors(&HostileActors);

			bool bInCombatWithPlayer = false;
			for (int32 HostileIndex = 0; HostileIndex < HostileActors.Num() && !bInCombatWithPlayer; HostileIndex++)
			{
				AFortPlayerPawn* HostilePlayerPawn = Cast<AFortPlayerPawn>(HostileActors[HostileIndex]);
				if (!HostilePlayerPawn)
				{
					continue;
				}

				AFortAthenaAIBotController* HostileBotController = Cast<AFortAthenaAIBotController>(HostilePlayerPawn->Controller);
				bInCombatWithPlayer = !HostileBotController || HostileBotController->bIsAnAthenaGameParticipant;
			}

			if (bInCombatWithPlayer)
			{
				return false;
			}
		}
	}

	return true;
}

void FortAthenaLivingWorldManager::UpdateActorsInfo(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->CachedConfig || !__this->CachedWorld || __this->ActorInfoUpdateQueue.IsEmpty())
	{
		return;
	}

	TArray<FLivingWorldActorUpdateInfo> ProcessedActorInfos;

	const int32 MaxActorUpdatesPerTick = static_cast<int32>(__this->CachedConfig->MaxActorUpdatesPerTick.GetValueAtLevel(0.0f));
	const float CurrentTime = UGameplayStatics::GetTimeSeconds(__this->CachedWorld);

	int32 NumUpdated = 0;
	while (!__this->ActorInfoUpdateQueue.IsEmpty())
	{
		if (MaxActorUpdatesPerTick > -1 && NumUpdated >= MaxActorUpdatesPerTick)
		{
			break;
		}

		FLivingWorldActorUpdateInfo ActorToUpdateInfo{};
		__this->ActorInfoUpdateQueue.Dequeue(ActorToUpdateInfo);

		AActor* Actor = ActorToUpdateInfo.Actor.Get();
		if (!IsValid(Actor))
		{
			continue;
		}

		++NumUpdated;

		__this->ActorDensityGrid.UpdateActor(Actor);
		for (const FGameplayTag& Tag : ActorToUpdateInfo.TagDensityToUpdate)
		{
			if (FFortAthenaLivingWorldDensityGrid* TagDensityGrid = __this->TagDensityGrids.Find(Tag))
			{
				TagDensityGrid->UpdateActor(Actor);
			}
		}

		if (ActorToUpdateInfo.Event)
		{
			if (IsActorCandidateForDespawn(__this, Actor, ActorToUpdateInfo.Event->DespawnCondition))
			{
				if (ActorToUpdateInfo.IsDespawnCandidateSinceTimestamp == -1.0f)
				{
					ActorToUpdateInfo.IsDespawnCandidateSinceTimestamp = CurrentTime;
				}

				if (ActorToUpdateInfo.IsDespawnCandidateSinceTimestamp + ActorToUpdateInfo.Event->DespawnCondition.TimeAsCandidateBeforeDespawn <= CurrentTime)
				{
					__this->ActorToDespawnQueue.Add(ActorToUpdateInfo);
					continue;
				}
			}
			else
			{
				ActorToUpdateInfo.IsDespawnCandidateSinceTimestamp = -1.0f;
			}
		}

		ProcessedActorInfos.Add(ActorToUpdateInfo);
	}

	for (const FLivingWorldActorUpdateInfo& ProcessedActorInfo : ProcessedActorInfos)
	{
		__this->ActorInfoUpdateQueue.Enqueue(ProcessedActorInfo);
	}
}

void FortAthenaLivingWorldManager::DespawnActors(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->CachedConfig)
	{
		return;
	}

	const int32 NumToProcess = (std::min)(static_cast<int32>(__this->CachedConfig->MaxActorDespawnPerTick.GetValueAtLevel(0.0f)), __this->ActorToDespawnQueue.Num());
	if (NumToProcess <= 0)
	{
		return;
	}

	for (int32 QueueIndex = 0; QueueIndex < NumToProcess; ++QueueIndex)
	{
		FLivingWorldActorUpdateInfo& UpdateInfo = __this->ActorToDespawnQueue[QueueIndex];
		AActor* Actor = UpdateInfo.Actor.Get();
		if (!Actor || !IsValid(Actor))
		{
			continue;
		}

		if (UpdateInfo.Event && !IsActorCandidateForDespawn(__this, Actor, UpdateInfo.Event->DespawnCondition))
		{
			__this->ActorInfoUpdateQueue.Enqueue(UpdateInfo);
			continue;
		}

		if (AFortPawn* FortPawn = Cast<AFortPawn>(Actor))
		{
			FortPawn->ForceKill(FGameplayTag{}, nullptr, nullptr);
		}
		else
		{
			Actor->K2_DestroyActor();
		}
	}

	__this->ActorToDespawnQueue.RemoveAt(0, NumToProcess);
}

void FortAthenaLivingWorldManager::CreateSpawnRequestFromEventRequest(UFortAthenaLivingWorldManager* __this, const FLivingWorldEventRequest& EventRequest)
{
	const FFortAthenaLivingWorldEvent* Event = EventRequest.RequestData.Event;
	UFortAthenaLivingWorldEventData* EventData = EventRequest.RequestData.EventData.Get();
	if (!Event || !EventData || !__this->CachedWorld)
	{
		return;
	}

	const bool bCanUseEQS = __this->EQSHelper && UEnvQueryManager::GetCurrent(__this->CachedWorld);
	if (!bCanUseEQS && __this->bVerboseLogging)
	{
		UE_LOG(LogLivingWorldManager, Error, TEXT("UFortAthenaLivingWorldManager::CreateSpawnRequestFromEventRequest : No EQS Helper defined for World (%s) using Generic Spawn Flow for Event (%s)."), *__this->CachedWorld->GetName(), *EventRequest.RequestData.GetName());
	}

	const TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> PointProvider = EventRequest.PointProviders.Num() > 0 ? EventRequest.PointProviders[0] : TScriptInterface<IFortAthenaLivingWorldPointProviderInterface>{};
	if (!PointProvider || !IsValid(PointProvider.ObjectPointer) || !IsPointProviderRegistered(__this, PointProvider.ObjectPointer))
	{
		__this->CancelEventRequest(EventRequest.RequestData);
		return;
	}

	FLivingWorldPendingEQSEventRequest PendingEQSRequest{};
	PendingEQSRequest.RequestData = EventRequest.RequestData;
	PendingEQSRequest.DefaultPosition = FAISystem::InvalidLocation;
	PendingEQSRequest.DefaultRotation = FRotator{};
	PendingEQSRequest.RequestedQueryTimestamp = -1.0f;
	for (int32 ActorIndex = 0; ActorIndex < EventRequest.RequestData.ActorCountToSpawn; ActorIndex++)
	{
		FLivingWorldPendingEQSRequestInfo RequestInfo{};
		RequestInfo.SpawnPosition = FAISystem::InvalidLocation;
		RequestInfo.PointProvider = PointProvider;
		RequestInfo.EQSRequestId = INDEX_NONE;
		RequestInfo.DensityPreRegistration = INDEX_NONE;
		PendingEQSRequest.RequestInfos.Add(RequestInfo);
	}

	const int32 ActorCount = FMath::Min(EventRequest.RequestData.ActorCountToSpawn, EventData->ActorDescriptions.Num());
	bool bNeedsEQS = false;
	for (int32 ActorIndex = 0; ActorIndex < ActorCount; ActorIndex++)
	{
		FLivingWorldPendingEQSRequestInfo& RequestInfo = PendingEQSRequest.RequestInfos[ActorIndex];
		const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription = EventData->ActorDescriptions[ActorIndex];

		UClass* SpawnerDataClass = nullptr;
		UClass* ActorTypeToSpawn = nullptr;
		float DensityRange = 0.0f;
		if (!GetDataToSpawnAndDensityRange(__this, ActorDescription, SpawnerDataClass, ActorTypeToSpawn, DensityRange))
		{
			if (__this->bVerboseLogging)
			{
				UE_LOG(LogLivingWorldManager, Error, TEXT("UFortAthenaLivingWorldManager::CreateSpawnRequestFromEventRequest : (%s) Spawn description %d didn't have any spawner data to spawn."), *EventData->GetName(), ActorIndex);
			}
			continue;
		}

		RequestInfo.SpawnerDataToSpawn = SpawnerDataClass;
		RequestInfo.ActorTypeToSpawn = ActorTypeToSpawn;
		const float DensityValue = ActorDescription.ActorDensityValue.GetValueAtLevel(0.0f);
		const bool bWantsEQS = bCanUseEQS && ActorDescription.SpawnAroundEnvironmentQuery;

		if (ActorDescription.bSpawnAroundDefaultPoint && PendingEQSRequest.DefaultPosition != FAISystem::InvalidLocation)
		{
			RequestInfo.DensityPreRegistration = PreRegisterInDensityGridsAndUpdateEncounterDensityReservoir(__this, PendingEQSRequest.DefaultPosition, DensityRange, DensityValue, EventRequest.RequestData.EncounterInstance, ActorDescription, RequestInfo.TagPreRegistrations);
			RequestInfo.SpawnRotation = PendingEQSRequest.DefaultRotation;
			if (bWantsEQS)
			{
				bNeedsEQS = true;
			}
			else
			{
				RequestInfo.SpawnPosition = PendingEQSRequest.DefaultPosition;
			}
			continue;
		}

		FVector PositionFromProvider = FAISystem::InvalidLocation;
		FRotator RotationFromProvider{};
		if (!PointProvider->GetValidLocation(MakeFilterRules(__this, Event, EventData, ActorIndex, ActorCount - ActorIndex), PositionFromProvider, RotationFromProvider))
		{
			if (__this->bVerboseLogging)
			{
				UE_LOG(LogLivingWorldManager, Error, TEXT("UFortAthenaLivingWorldManager::CreateSpawnRequestFromEventRequest : (%s) PointProvider(%s) couldn't provide a valid spawning location."), *EventData->GetName(), *PointProvider.ObjectPointer->GetName());
			}
			continue;
		}

		if (PendingEQSRequest.DefaultPosition == FAISystem::InvalidLocation)
		{
			PendingEQSRequest.DefaultPosition = PositionFromProvider;
			PendingEQSRequest.DefaultRotation = RotationFromProvider;
		}

		RequestInfo.DensityPreRegistration = PreRegisterInDensityGridsAndUpdateEncounterDensityReservoir(__this, PositionFromProvider, DensityRange, DensityValue, EventRequest.RequestData.EncounterInstance, ActorDescription, RequestInfo.TagPreRegistrations);
		RequestInfo.SpawnRotation = RotationFromProvider;

		if (ActorDescription.bSpawnAroundDefaultPoint && bWantsEQS)
		{
			bNeedsEQS = true;
		}
		else
		{
			RequestInfo.SpawnPosition = PositionFromProvider;
		}
	}

	if (bNeedsEQS && bCanUseEQS)
	{
		__this->PendingEQSRequests.Add(PendingEQSRequest);
		return;
	}

	RequestAsyncSpawn(__this, PendingEQSRequest);
}

void FortAthenaLivingWorldManager::RequestAsyncSpawn(UFortAthenaLivingWorldManager* __this, FLivingWorldPendingEQSEventRequest& Request)
{
	UAthenaAISpawner* SpawnerSystem = __this->CachedWorld ? UFortAIFunctionLibrary::GetAISpawner(__this->CachedWorld) : nullptr;
	if (!SpawnerSystem)
	{
		__this->CancelEQSRequest(Request);
		return;
	}

	struct FActorSpawn
	{
		int32 SpawnRequestID;
		UClass* ActorClass;
		FVector SpawnPosition;
		FRotator SpawnRotation;
	};

	static int32 NextActorSpawnRequestID = -2;
	TArray<FActorSpawn> ActorSpawns;

	FLivingWorldPendingActorSpawnEventRequest SpawnRequest{};
	SpawnRequest.RequestData = Request.RequestData;

	for (int32 RequestInfoIndex = 0; RequestInfoIndex < Request.RequestInfos.Num(); RequestInfoIndex++)
	{
		FLivingWorldPendingEQSRequestInfo& RequestInfo = Request.RequestInfos[RequestInfoIndex];
		int32 SpawnRequestID = INDEX_NONE;
		if (RequestInfo.SpawnPosition != FAISystem::InvalidLocation)
		{
			UClass* ActorClass = GetActorClassToSpawn(RequestInfo.SpawnerDataToSpawn, RequestInfo.ActorTypeToSpawn);
			if (ActorClass)
			{
				SpawnRequestID = NextActorSpawnRequestID--;
				ActorSpawns.Add({ SpawnRequestID, ActorClass, RequestInfo.SpawnPosition, RequestInfo.SpawnRotation });
			}
			else
			{
				SpawnRequestID = RequestSpawnToAISpawnerSystem(__this, SpawnerSystem, RequestInfo.SpawnPosition, RequestInfo.SpawnRotation, RequestInfo.SpawnerDataToSpawn);
			}
		}

		if (SpawnRequestID == INDEX_NONE)
		{
			RemovePreRegistrationFromDensityGridAndUpdateDensityReservoir(__this, RequestInfo.DensityPreRegistration, Request.RequestData.EncounterInstance, RequestInfo.TagPreRegistrations);
			if (RequestInfo.PointProvider && IsValid(RequestInfo.PointProvider.GetObjectRef()))
			{
				RequestInfo.PointProvider->OnSpawnedActorFailed();
			}

			continue;
		}

		FLivingWorldPendingActorSpawnInfo ActorInfo{};
		ActorInfo.SpawnPosition = RequestInfo.SpawnPosition;
		ActorInfo.PointProvider = RequestInfo.PointProvider;
		ActorInfo.SpawnRequestID = SpawnRequestID;
		ActorInfo.DensityPreRegistration = RequestInfo.DensityPreRegistration;
		ActorInfo.TagPreRegistrations = MoveTemp(RequestInfo.TagPreRegistrations);
		SpawnRequest.ActorInfos.Add(ActorInfo);
		RequestInfo.DensityPreRegistration = INDEX_NONE;
	}

	if (SpawnRequest.ActorInfos.Num() <= 0)
	{
		__this->CancelEventRequest(Request.RequestData);
		return;
	}

	__this->PendingActorSpawnRequests.Add(SpawnRequest);

	for (const FActorSpawn& ActorSpawn : ActorSpawns)
	{
		FActorSpawnParameters SpawnParameters{};
		SpawnParameters.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
		AActor* SpawnedActor = __this->CachedWorld->SpawnActor(ActorSpawn.ActorClass, &ActorSpawn.SpawnPosition, &ActorSpawn.SpawnRotation, SpawnParameters);
		__this->OnActorSpawned(SpawnedActor, ActorSpawn.SpawnRequestID);
	}
}

void FortAthenaLivingWorldManager::ProcessEQSRequests(UFortAthenaLivingWorldManager* __this)
{
	if (__this->PendingEQSRequests.Num() <= 0)
	{
		return;
	}

	if (__this->PendingEQSResultsRequest.IsSet())
	{
		FLivingWorldPendingEQSEventRequest& PendingRequest = __this->PendingEQSResultsRequest.GetValueRef();
		if (PendingRequest.RequestedQueryTimestamp + LivingWorldManagerCVars::SpawnRequestPendingForEQSResultTimeOut >= __this->CachedWorld->GetTimeSeconds())
		{
			return;
		}

		bool bIsWaitingForEQS = false;
		if (UFortEnvQueryManager* EnvQueryManager = Cast<UFortEnvQueryManager>(UEnvQueryManager::GetCurrent(__this->CachedWorld)))
		{
			for (const FLivingWorldPendingEQSRequestInfo& RequestInfo : PendingRequest.RequestInfos)
			{
				if (RequestInfo.EQSRequestId != INDEX_NONE && EnvQueryManager->HasRunningQueryWithId(RequestInfo.EQSRequestId))
				{
					bIsWaitingForEQS = true;
				}
			}

			if (bIsWaitingForEQS)
			{
				return;
			}
		}

		ensureMsgf(bIsWaitingForEQS, TEXT("Event %s is stuck in the pending EQS Results but none of its requested eqs are in the manager. Cancelling the request."), *PendingRequest.RequestData.GetName());

		__this->CancelEQSRequest(PendingRequest);
		__this->PendingEQSResultsRequest.Reset();
		return;
	}

	if (!__this->EQSHelper || !UEnvQueryManager::GetCurrent(__this->CachedWorld))
	{
		return;
	}

	__this->PendingEQSResultsRequest.Emplace(MoveTemp(__this->PendingEQSRequests[0]));
	__this->PendingEQSRequests.RemoveAt(0);

	FLivingWorldPendingEQSEventRequest& PendingRequest = __this->PendingEQSResultsRequest.GetValueRef();
	if (!ensure(PendingRequest.DefaultPosition != FAISystem::InvalidLocation))
	{
		__this->CancelEQSRequest(PendingRequest);
		__this->PendingEQSResultsRequest.Reset();
		return;
	}

	if (!RequestEQSForPendingEQSResultRequest(__this))
	{
		RequestAsyncSpawn(__this, PendingRequest);
		__this->PendingEQSResultsRequest.Reset();
		return;
	}

	PendingRequest.RequestedQueryTimestamp = __this->CachedWorld->GetTimeSeconds();
}

bool FortAthenaLivingWorldManager::RequestEQSForPendingEQSResultRequest(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->PendingEQSResultsRequest.IsSet() || !__this->EQSHelper)
	{
		return false;
	}

	UEnvQueryManager* EnvQueryManager = UEnvQueryManager::GetCurrent(__this->CachedWorld);
	if (!EnvQueryManager)
	{
		return false;
	}

	FLivingWorldPendingEQSEventRequest& PendingRequest = __this->PendingEQSResultsRequest.GetValueRef();
	UFortAthenaLivingWorldEventData* EventData = PendingRequest.RequestData.EventData.Get();
	if (!EventData)
	{
		return false;
	}

	__this->EQSHelper->K2_SetActorLocationAndRotation(PendingRequest.DefaultPosition, PendingRequest.DefaultRotation, false, nullptr, true);

	for (int32 RequestInfoIndex = 0; RequestInfoIndex < PendingRequest.RequestInfos.Num() && RequestInfoIndex < EventData->ActorDescriptions.Num(); RequestInfoIndex++)
	{
		if (!EventData->ActorDescriptions.IsValidIndex(RequestInfoIndex))
		{
			break;
		}
		FLivingWorldPendingEQSRequestInfo& RequestInfo = PendingRequest.RequestInfos[RequestInfoIndex];
		if (RequestInfo.bHasCompletedEQS)
		{
			continue;
		}

		const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription = EventData->ActorDescriptions[RequestInfoIndex];
		if (ActorDescription.bSpawnAroundDefaultPoint && ActorDescription.SpawnAroundEnvironmentQuery)
		{
			if (RequestInfo.SpawnPosition == FAISystem::InvalidLocation)
			{
				FEnvQueryRequest QueryRequest(ActorDescription.SpawnAroundEnvironmentQuery, __this->EQSHelper);
				const FQueryFinishedSignature QueryFinishedDelegate = FQueryFinishedSignature::CreateWeakLambda(__this, [__this](TSharedPtr<FEnvQueryResult> Result)
					{
						OnEQSRequestFinished(__this, Result);
					});
				RequestInfo.EQSRequestId = EnvQueryManager->RunQuery(QueryRequest, EEnvQueryRunMode::AllMatching, QueryFinishedDelegate);
				return true;
			}
		}
		else if (__this->bVerboseLogging && !ActorDescription.bSpawnAroundDefaultPoint)
		{
			UE_LOG(LogLivingWorldManager, Error, TEXT("UFortAthenaLivingWorldManager::RequestPendingEQSRequestEQS : Event (%S) Actor Spawn Description (%i) is set to spawn around default point but doesn't have an env query defined."), *PendingRequest.RequestData.GetName(), RequestInfoIndex);
		}
	}

	return false;
}

void FortAthenaLivingWorldManager::OnEQSRequestFinished(UFortAthenaLivingWorldManager* __this, TSharedPtr<FEnvQueryResult> Result)
{
	if (!__this->PendingEQSResultsRequest.IsSet() || !Result.IsValid() || Result.Get()->IsAborted())
	{
		return;
	}

	FLivingWorldPendingEQSEventRequest& PendingRequest = __this->PendingEQSResultsRequest.GetValueRef();
	UFortAthenaLivingWorldEventData* EventData = PendingRequest.RequestData.EventData.Get();

	bool bFoundRequestInfo = false;
	for (int32 RequestInfoIndex = 0; RequestInfoIndex < PendingRequest.RequestInfos.Num(); RequestInfoIndex++)
	{
		FLivingWorldPendingEQSRequestInfo& RequestInfo = PendingRequest.RequestInfos[RequestInfoIndex];
		if (Result.Get()->QueryID != RequestInfo.EQSRequestId)
		{
			continue;
		}

		bFoundRequestInfo = true;
		RequestInfo.bHasCompletedEQS = true;

		
		TArray<FVector> Locations;
		Result.Get()->GetAllAsLocations(Locations);
		if (Locations.Num() <= 0)
		{
			if (__this->bVerboseLogging)
			{
				UE_LOG(LogLivingWorldManager, Error, TEXT("UFortAthenaLivingWorldManager::OnEQSRequestFinished : EQS didn't return any location for event data %s Entry %d."), *PendingRequest.RequestData.GetName(), RequestInfoIndex);
			}
		}
		else
		{
			RequestInfo.SpawnPosition = Locations[FMath::RandHelper(Locations.Num())];

			const float DensityValue = __this->ActorDensityGrid.GetPreRegistrationDensityValue(RequestInfo.DensityPreRegistration);
			const float DensityRange = __this->ActorDensityGrid.GetPreRegistrationRadius(RequestInfo.DensityPreRegistration);
			__this->ActorDensityGrid.UnregisterPreRegistration(RequestInfo.DensityPreRegistration);
			RequestInfo.DensityPreRegistration = __this->ActorDensityGrid.PreRegisterActor(RequestInfo.SpawnPosition, DensityRange, DensityValue);

			if (EventData && EventData->ActorDescriptions.IsValidIndex(RequestInfoIndex) && EventData->ActorDescriptions[RequestInfoIndex].bUpdateDefaultPosition)
			{
				PendingRequest.DefaultPosition = RequestInfo.SpawnPosition;
			}
		}

		RequestInfo.EQSRequestId = INDEX_NONE;
		break;
	}

	if (!RequestEQSForPendingEQSResultRequest(__this))
	{
		RequestAsyncSpawn(__this, PendingRequest);
		__this->PendingEQSResultsRequest.Reset();
	}
}

bool FortAthenaLivingWorldManager::IsPointWithinFilterRules(UFortAthenaLivingWorldManager* __this, const AFortGameStateAthena* GameState, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules, const FVector& Point)
{
	if (__this && FilterRules.bCheckForActorDensity && __this->GetActorDensity(Point, FilterRules.DensityComputationRange) + FilterRules.DensityCostOfEvent > FilterRules.MaxActorDensity)
	{
		return false;
	}

	if (!GameState)
	{
		return false;
	}

	if (AFortSafeZoneIndicator* SafeZoneIndicator = GameState->SafeZoneIndicator)
	{
		const float TimeSeconds = __this ? __this->CachedWorld->GetTimeSeconds() : 0.0f;
		const bool bShrinking = TimeSeconds >= SafeZoneIndicator->SafeZoneStartShrinkTime && TimeSeconds < SafeZoneIndicator->SafeZoneFinishShrinkTime;

		FVector SafeZoneCenter{};
		float SafeZoneRadius = 0.0f;
		if (FilterRules.bOnlyPointsInNextSafeZone || (FilterRules.bOnlyPointInNextSafeZoneIfStormShrinking && bShrinking))
		{
			SafeZoneCenter = FVector{ SafeZoneIndicator->NextCenter.X, SafeZoneIndicator->NextCenter.Y, SafeZoneIndicator->NextCenter.Z };
			SafeZoneRadius = SafeZoneIndicator->NextRadius;
		}
		else if (FilterRules.bOnlyPointsInSafeZone)
		{
			SafeZoneCenter = SafeZoneIndicator->K2_GetActorLocation();
			SafeZoneRadius = SafeZoneIndicator->Radius;
		}

		if (SafeZoneRadius > 0.0f)
		{
			const float DeltaX = SafeZoneCenter.X - Point.X;
			const float DeltaY = SafeZoneCenter.Y - Point.Y;
			if (DeltaX * DeltaX + DeltaY * DeltaY > SafeZoneRadius * SafeZoneRadius)
			{
				return false;
			}
		}
	}

	const bool bHasMaxDistance = FilterRules.MaxDistanceToPlayer > 0.0f;
	const bool bHasMinDistance = FilterRules.MinDistanceToPlayer > 0.0f;
	if ((!bHasMaxDistance && !bHasMinDistance) || FilterRules.bCanSpawnWithoutMatchingPlayerDistance || !__this)
	{
		return true;
	}

	const FFortAthenaLivingWorldPlayerTracker& PlayerTracker = __this->PlayerTracker;

	if (bHasMaxDistance)
	{
		TArray<FSimpleBVTreeElement> PlayersInRange;

		if (bHasMinDistance)
		{
			const float SquaredRadiusToCheck[2] = { FMath::Square(FilterRules.MaxDistanceToPlayer), FMath::Square(FilterRules.MinDistanceToPlayer) };
			int32 NumberOfPlayerInRange[2] = { 0, 0 };
			PlayerTracker.GetNumberOfPlayerPawnInRange(Point, FilterRules.MaxDistanceToPlayer, SquaredRadiusToCheck, NumberOfPlayerInRange, PlayersInRange);
			return NumberOfPlayerInRange[0] > 0 && NumberOfPlayerInRange[1] == 0;
		}

		const float SquaredRadiusToCheck = FMath::Square(FilterRules.MaxDistanceToPlayer);
		int32 NumberOfPlayerInRange = 0;
		PlayerTracker.GetNumberOfPlayerPawnInRange(Point, FilterRules.MaxDistanceToPlayer, MakeArrayView(&SquaredRadiusToCheck, 1), MakeArrayView(&NumberOfPlayerInRange, 1), PlayersInRange);
		return NumberOfPlayerInRange > 0;
	}

	const float SquaredRadiusToCheck = FMath::Square(FilterRules.MinDistanceToPlayer);
	int32 NumberOfPlayerInRange = 0;
	PlayerTracker.GetNumberOfPlayerPawnInRange(Point, FilterRules.MinDistanceToPlayer, MakeArrayView(&SquaredRadiusToCheck, 1), MakeArrayView(&NumberOfPlayerInRange, 1));
	return NumberOfPlayerInRange == 0;
}

bool FortAthenaLivingWorldManager::IsPointProviderRegistered(UFortAthenaLivingWorldManager* __this, const UObject* PointProvider)
{
	for (int32 ProviderIndex = 0; ProviderIndex < __this->PointProviders.Num(); ProviderIndex++)
	{
		if (__this->PointProviders[ProviderIndex].ObjectPointer == PointProvider)
		{
			return true;
		}
	}

	return false;
}

void FortAthenaLivingWorldManager::RegisterPointProvider(UFortAthenaLivingWorldManager* __this, AActor* PointProvider)
{
	if (!__this || !__this->CachedConfig || !PointProvider || IsPointProviderRegistered(__this, PointProvider))
	{
		return;
	}

	TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> PointProviderInterface{};
	PointProviderInterface.ObjectPointer = PointProvider;
	PointProviderInterface.InterfacePointer = PointProvider->GetInterfaceAddress(IFortAthenaLivingWorldPointProviderInterface::StaticClass());
	if (!PointProviderInterface.InterfacePointer)
	{
		return;
	}

	__this->PointProviders.Add(PointProviderInterface);
	__this->AddPointProviderToEventRuntimeData(PointProviderInterface);
}

void FortAthenaLivingWorldManager::UnregisterPointProvider(UFortAthenaLivingWorldManager* __this, AActor* PointProvider)
{
	if (!__this || !PointProvider)
	{
		return;
	}

	for (int32 ProviderIndex = 0; ProviderIndex < __this->PointProviders.Num(); ProviderIndex++)
	{
		if (__this->PointProviders[ProviderIndex].ObjectPointer != PointProvider)
		{
			continue;
		}

		const TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> PointProviderInterface = __this->PointProviders[ProviderIndex];
		__this->PointProviders.Remove(ProviderIndex);
		__this->RemovePointProviderFromEventRuntimeData(PointProviderInterface);

		return;
	}
}

void FortAthenaLivingWorldManager::ClusterPoints(UFortAthenaLivingWorldManager* __this, const TArray<FVector>& Points, TArray<FVector>& ClusteredPoints)
{
	if (!ensure(__this->CachedConfig))
	{
		return;
	}

	ClusteredPoints.Reset();

	if (Points.Num() <= 0)
	{
		return;
	}

	const float HalfClusterSize = __this->CachedConfig->PointClusterSize.GetValueAtLevel(0.0f) * 0.5f;

	if (HalfClusterSize <= 0.0f)
	{
		ClusteredPoints.Append(Points);
		return;
	}

	TArray<FBox> Clusters;
	for (const FVector& Point : Points)
	{
		bool bIsInsideCluster = false;
		for (const FBox& Cluster : Clusters)
		{
			if (Cluster.IsInsideXY(Point))
			{
				bIsInsideCluster = true;
				break;
			}
		}

		if (bIsInsideCluster)
		{
			continue;
		}

		Clusters.Add(FBox::BuildAABB(Point, FVector(HalfClusterSize)));
		ClusteredPoints.Add(Point);
	}
}

void FortAthenaLivingWorldManager::BeginPlay(UFortAthenaLivingWorldManager* __this)
{
	Originals::BeginPlay(__this);

	AActor* Owner = __this->GetOwner();
	UWorld* World = Owner ? Owner->GetWorld() : nullptr;
	if (!World || !World->AuthorityGameMode)
	{
		return;
	}

	__this->CachedWorld = World;
	__this->bToggleActorOnMinimap = true;

	if (AFortGameStateAthena* GameStateAthena = Cast<AFortGameStateAthena>(World->GameState))
	{
		if (GameStateAthena->bPlaylistDataIsLoaded)
		{
			__this->OnCurrentPlaylistLoaded(GameStateAthena->GetCurrentPlaylistName(), GameStateAthena->GetAthenaPlaylistContextTags());
		}
		else
		{
			GameStateAthena->OnCurrentPlaylistLoaded.AddUnique(__this, FName(L"OnCurrentPlaylistLoaded", EFindName::FNAME_Add));
		}
	}
	else if (AFortGameModeZone* GameModeZone = Cast<AFortGameModeZone>(World->AuthorityGameMode))
	{
		__this->OnWorldInitPostDataLoadDelegateHandle = FortGameModeZone::RegisterOrCallWorldPostDataLoad(GameModeZone, TDelegate<void(const FGameplayTagContainer&)>::CreateWeakLambda(__this, [__this](const FGameplayTagContainer& ContextTags)
		{
			__this->OnWorldFinishedInitialization(ContextTags);
		}));
	}
}

void FortAthenaLivingWorldManager::Initialize(UFortAthenaLivingWorldManager* __this)
{
	if (!__this->PrimaryComponentTick.bCanEverTick)
	{
		__this->PrimaryComponentTick.bCanEverTick = true;
		__this->PrimaryComponentTick.bStartWithTickEnabled = true;

		static void (*UActorComponent__RegisterComponentTickFunctions)(UActorComponent* __this, bool bRegister) = decltype(UActorComponent__RegisterComponentTickFunctions)(__this->VTable[0x6C]);
		UActorComponent__RegisterComponentTickFunctions(__this, true);
	}


	if (!__this->IsComponentTickEnabled())
	{
		__this->SetComponentTickEnabled(true);
	}

	Originals::Initialize(__this);

	if (!__this->CachedConfig)
	{
		return;
	}

	for (TActorIterator<AFortAthenaPatrolPathPointProvider> It(__this->CachedWorld); It; ++It)
	{
		AFortAthenaPatrolPathPointProvider* PointProvider = *It;
		if (PointProvider->RuntimePatrolPathWeakPtr.Get())
		{
			PointProvider->CachedLivingWorldManager = __this;
			RegisterPointProvider(__this, PointProvider);
		}
	}

	for (TActorIterator<AFortAthenaPointAroundPlayerProvider> It(__this->CachedWorld); It; ++It)
	{
		AFortAthenaPointAroundPlayerProvider* PointProvider = *It;
		if (PointProvider->bStartEnabled && PointProvider->CachedGameState)
		{
			RegisterPointProvider(__this, PointProvider);
		}
	}
}

void FortAthenaLivingWorldManager::TickComponent(UFortAthenaLivingWorldManager* __this, float DeltaTime, int32 TickType, void* ThisTickFunction)
{
	Originals::TickComponent(__this, DeltaTime, TickType, ThisTickFunction);

	if (!__this->CachedConfig || !__this->CachedWorld)
	{
		return;
	}

	static constexpr float PlayerTrackerRefreshInterval = 1.0f;
	__this->PlayerTracker.UpdateTimeSinceLastRefresh(DeltaTime);
	if (__this->PlayerTracker.TimeSinceLastRefresh >= PlayerTrackerRefreshInterval)
	{
		__this->PlayerTracker.RefreshTree(*__this->CachedWorld, Cast<AFortGameStateAthena>(__this->CachedWorld->GameState));
	}
	UpdateActorsInfo(__this);
	DespawnActors(__this);

	const float TimeSeconds = __this->CachedWorld->GetTimeSeconds();
	if (__this->bToggleGenerateEvents && TimeSeconds >= __this->NextEventGenerationTime)
	{
		__this->NextEventGenerationTime = TimeSeconds + __this->CachedConfig->MinimumEventGenerationInterval.GetValueAtLevel(0.0f);
		GenerateEvents(__this);
	}

	UpdateEncounterInstances(__this);

	ProcessEventRequests(__this);
	ProcessEQSRequests(__this);
}

UFortAthenaLivingWorldManager* FortAthenaLivingWorldManager::GetCurrent(UWorld* World)
{
	AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(World->GameState);
	return GameState ? Cast<UFortAthenaLivingWorldManager>(GameState->GetComponentByClass(UFortAthenaLivingWorldManager::StaticClass())) : nullptr;
}

void FortAthenaLivingWorldManager::LoadModule()
{
	FMemoryLibrary::DetourHook(0x536b014, Initialize, Originals::Initialize);
	FMemoryLibrary::VFTHook(UFortAthenaLivingWorldManager::GetDefaultObj()->VTable, 0x6E, BeginPlay, Originals::BeginPlay);
	FMemoryLibrary::VFTHook(UFortAthenaLivingWorldManager::GetDefaultObj()->VTable, 0x71, TickComponent, Originals::TickComponent);
}
