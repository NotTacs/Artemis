#pragma once
#include "CoreMinimal.h"

namespace LivingWorldManagerCVars
{
	extern float SpawnRequestPendingForEQSResultTimeOut;
}

class FortAthenaLivingWorldManager
{
private:
	class Originals
	{
	public:
		static inline void (*Initialize)(UFortAthenaLivingWorldManager* __this);
		static inline void (*BeginPlay)(UFortAthenaLivingWorldManager* __this);
		static inline void (*TickComponent)(UFortAthenaLivingWorldManager* __this, float DeltaTime, int32 TickType, void* ThisTickFunction);
	};

	struct FActiveEvent
	{
		const FFortAthenaLivingWorldEvent* Event;
		UFortAthenaLivingWorldEventData* EventData;
		FLivingWorldEventRuntimeData* EventRuntimeData;
	};

	static inline int32 RequestIdGenerator = 0;
	static UClass* ResolveSpawnerDataClass(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription);
	static bool GetSpawnerDataCullDistance(UClass* SpawnerDataClass, float& OutNetCullDistance);
	static float GetDensityComputationRange(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription);
	static bool GetDataToSpawnAndDensityRange(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDescription, UClass*& OutSpawnerDataClass, UClass*& OutActorTypeToSpawn, float& OutDensityRange);
	static int32 PreRegisterInDensityGridsAndUpdateEncounterDensityReservoir(UFortAthenaLivingWorldManager* __this, const FVector& Position, float DensityRange, float DensityValue, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, const FFortAthenaLivingWorldEventDataActorSpawnDescription& ActorDesc, TArray<FLivingWorldTagPreRegistration, TInlineAllocator<1>>& OutTagPreRegistrations);
	static void RemovePreRegistrationFromDensityGridAndUpdateDensityReservoir(UFortAthenaLivingWorldManager* __this, int32& IndexHandle, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, TArray<FLivingWorldTagPreRegistration, TInlineAllocator<1>>& TagPreRegistrations);
	static FFortAthenaLivingWorldPointProviderFilterRules MakeFilterRules(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldEvent* Event, const UFortAthenaLivingWorldEventData* EventData, int32 FirstActorIndex, int32 ActorCount);
	static TScriptInterface<IFortAthenaLivingWorldPointProviderInterface> GetRandomPointProvider(const FLivingWorldEventRuntimeData* EventRuntimeData, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules);
	static void GenerateEvents(UFortAthenaLivingWorldManager* __this);
	static void ProcessCategory(UFortAthenaLivingWorldManager* __this, const FFortAthenaLivingWorldCategory* Category);
	static void ComputeActiveEvents(UFortAthenaLivingWorldManager* __this, const UDataTable* EventTable, TArray<const FFortAthenaLivingWorldEvent*>& ActiveEvents, float& ActiveEventsTotalWeight, UFortAthenaLivingWorldEncounterInstance* EncounterInstance);
	static void GenerateEventRequests(UFortAthenaLivingWorldManager* __this, UFortAthenaLivingWorldEncounterInstance* EncounterInstance, const FFortAthenaLivingWorldCategory* Category, UDataTable* EventTable, int32 MaxSpawnCount);
	static int32 GetTotalEncounterInstanceActorCount(UFortAthenaLivingWorldManager* __this, const UFortAthenaLivingWorldEncounterInstance* EncounterInstance);
	static void UpdateEncounterInstances(UFortAthenaLivingWorldManager* __this);
	static void ProcessEventRequests(UFortAthenaLivingWorldManager* __this);
	static void CreateSpawnRequestFromEventRequest(UFortAthenaLivingWorldManager* __this, const FLivingWorldEventRequest& EventRequest);
	static int32 RequestSpawnToAISpawnerSystem(UFortAthenaLivingWorldManager* __this, UAthenaAISpawner* SpawnerSystem, const FVector& SpawnPosition, const FRotator& SpawnRotation, UClass* SpawnerDataClass);
	static UClass* GetActorClassToSpawn(UClass* SpawnerDataClass, UClass* ActorTypeToSpawn);
	static void RequestAsyncSpawn(UFortAthenaLivingWorldManager* __this, FLivingWorldPendingEQSEventRequest& Request);
	static void ProcessEQSRequests(UFortAthenaLivingWorldManager* __this);
	static bool RequestEQSForPendingEQSResultRequest(UFortAthenaLivingWorldManager* __this);
	static void OnEQSRequestFinished(UFortAthenaLivingWorldManager* __this, TSharedPtr<FEnvQueryResult> Result);
	static bool IsPointProviderRegistered(UFortAthenaLivingWorldManager* __this, const UObject* PointProvider);
	static bool IsActorCandidateForDespawn(UFortAthenaLivingWorldManager* __this, AActor* Actor, const FFortAthenaLivingWorldEventDespawnCondition& DespawnCondition);
	static void UpdateActorsInfo(UFortAthenaLivingWorldManager* __this);
	static void DespawnActors(UFortAthenaLivingWorldManager* __this);
public:
	static bool IsPointWithinFilterRules(UFortAthenaLivingWorldManager* __this, const AFortGameStateAthena* GameState, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules, const FVector& Point);
	static void RegisterPointProvider(UFortAthenaLivingWorldManager* __this, AActor* PointProvider);
	static void UnregisterPointProvider(UFortAthenaLivingWorldManager* __this, AActor* PointProvider);
	static void ClusterPoints(UFortAthenaLivingWorldManager* __this, const TArray<FVector>& Points, TArray<FVector>& ClusteredPoints);
	static void BeginPlay(UFortAthenaLivingWorldManager* __this);
	static void Initialize(UFortAthenaLivingWorldManager* __this);
	static void TickComponent(UFortAthenaLivingWorldManager* __this, float DeltaTime, int32 TickType, void* ThisTickFunction);
	static UFortAthenaLivingWorldManager* GetCurrent(UWorld* World);
	static void LoadModule();
};
