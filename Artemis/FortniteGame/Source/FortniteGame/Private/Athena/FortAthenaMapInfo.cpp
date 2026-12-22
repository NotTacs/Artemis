#include "pch.h"
#include "../../Public/Athena/FortAthenaMapInfo.h"
#include "Engine/Source/Runtime/Engine/Public/EngineUtils.h"
bool FortAthenaMapInfo::UpdateBuildingContainerSpawns(AFortAthenaMapInfo* __this)
{
	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* GameStateAthena = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	AFortGameModeAthena* GameModeAthena = World ? Cast<AFortGameModeAthena>(World->AuthorityGameMode) : nullptr;
	if (!GameStateAthena)
	{
		return false;
	}

	for (TActorIterator<ABuildingContainer> It(World); It; ++It)
	{
		ABuildingContainer* Container = *It;
		if (!Container || Container->IsActorBeingDestroyed() || !Container->AreBuildingContainersSupportedByGameMode())
		{
			continue;
		}

		if (GameModeAthena && GameModeAthena->ShouldDestroyActor(Container->Class, Container->GetActorLocation()))
		{
			Container->K2_DestroyActor();
			continue;
		}

		Container->AthenaPostApplyPlaylistDataTables(true);
	}

	return true;
}