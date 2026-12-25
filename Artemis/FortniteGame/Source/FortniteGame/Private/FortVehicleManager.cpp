#include "pch.h"
#include "../Public/FortVehicleManager.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortAthenaVehicleSpawner.h"

void FortVehicleManager::UpdateVehicleSpawns(AFortVehicleManager* __this)
{
	UWorld* World = __this->GetWorld();
	if (!World)
	{
		return;
	}

	TMap<UFortVehicleItemDefinition*, UClass*> VehicleClassesByItemDef;
	for (TActorIterator<AFortAthenaVehicleSpawner> It(World); It; ++It)
	{
		AFortAthenaVehicleSpawner* Spawner = *It;
		if (!Spawner->bVehicleSpawned)
		{
			Spawner->SpawnVehicle();
		}

		if (UFortVehicleItemDefinition* VehicleItemDef = Spawner->GetFortVehicleItemDef())
		{
			VehicleClassesByItemDef.FindOrAdd(VehicleItemDef) = Spawner->GetVehicleClass();
		}
	}

	for (const TPair<UFortVehicleItemDefinition*, UClass*>& Pair : VehicleClassesByItemDef)
	{
		TArray<AActor*> SpawnedVehicles;
		for (AFortAthenaVehicle* Vehicle : __this->Vehicles)
		{
			if (IsValid(Vehicle) && Pair.Value() && Vehicle->IsA(Pair.Value()))
			{
				SpawnedVehicles.Add(Vehicle);
			}
		}

		__this->OnVehicleSpawnsUpdatedEvent.Broadcast(Pair.Key(), SpawnedVehicles, SpawnedVehicles.Num());
	}
}

void FortVehicleManager::LoadModule()
{
	FMemoryLibrary::MidHook(0x4B646C7, [](FMidHookContext& Context)
		{
			AFortWorldSettings* WorldSettings = Cast<AFortWorldSettings>(reinterpret_cast<UObject*>(Context.Rax));
			if (WorldSettings && WorldSettings->VehicleManager)
			{
				UE_LOG(LogFort, Log, TEXT("AFortGameStateAthena::UpdatePlaylistDependentData UpdateVehicleSpawns called."));
				UpdateVehicleSpawns(WorldSettings->VehicleManager);
			}
		});
}