#include "pch.h"
#include "../../Public/Athena/FortAthenaVehicleSpawner.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

bool FortAthenaVehicleSpawner::ShouldSelfSpawnVehicle(AFortAthenaVehicleSpawner* __this)
{
	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* AthenaGameState = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	if (!AthenaGameState)
	{
		return false;
	}

	if (!AthenaGameState->bPlaylistDataIsLoaded)
	{
		UE_LOG(LogFort, Verbose, TEXT("%s [%s] Playlist data isn't loaded yet."), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(__this));
		return false;
	}

	UFortVehicleItemDefinition* VehicleItemDefinition = __this->GetFortVehicleItemDef();
	if (!VehicleItemDefinition)
	{
		return false;
	}

	const float VehicleMinPercent = FMath::Clamp(VehicleItemDefinition->VehicleMinSpawnPercent.GetValueAtLevel(0.0f) * 0.01f, 0.0f, 1.0f);
	const float VehicleMaxPercent = FMath::Clamp(VehicleItemDefinition->VehicleMaxSpawnPercent.GetValueAtLevel(0.0f) * 0.01f, 0.0f, 1.0f);
	const float VehicleSpawnPercent = FMath::Lerp(VehicleMinPercent, VehicleMaxPercent, FMath::FRand());

	UE_LOG(LogFort, Log, TEXT("%s [%s] MinPercent[%.2f] MaxPercent[%.2f] SpawnPercent[%.2f]"), ANSI_TO_TCHAR(__FUNCTION__), *GetNameSafe(__this), VehicleMinPercent, VehicleMaxPercent, VehicleSpawnPercent);

	return VehicleSpawnPercent >= FMath::FRand();
}


void FortAthenaVehicleSpawner::BeginPlay(AFortAthenaVehicleSpawner* __this)
{
	Originals::BeginPlay(__this);

	UE_LOG(LogFort, Log, TEXT("%s BeginPlay."), ANSI_TO_TCHAR(__FUNCTION__));

	if (__this->GetLocalRole() == ENetRole::ROLE_Authority && !__this->bVehicleSpawned && ShouldSelfSpawnVehicle(__this))
	{
		__this->SpawnVehicle();
	}
}

void FortAthenaVehicleSpawner::CheckForSelfSpawn(AFortAthenaVehicleSpawner* __this)
{
	if (!__this->bVehicleSpawned && ShouldSelfSpawnVehicle(__this))
	{
		__this->SpawnVehicle();
	}
}

void FortAthenaVehicleSpawner::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortAthenaVehicleSpawner::GetDefaultObj()->VTable, 0x6F, BeginPlay, Originals::BeginPlay);
}
