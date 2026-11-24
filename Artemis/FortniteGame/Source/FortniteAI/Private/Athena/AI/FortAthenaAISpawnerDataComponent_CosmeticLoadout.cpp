#include "pch.h"
#include "../../../Public/Athena/AI/FortAthenaAISpawnerDataComponent_CosmeticLoadout.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaAISpawnerDataComponent_CosmeticLoadout::OnSpawned(UFortAthenaAISpawnerDataComponent_CosmeticLoadout* __this, APawn* PawnAI)
{
	Originals::OnSpawned(__this, PawnAI);

	AFortAthenaAIBotController* FortAIController = PawnAI ? Cast<AFortAthenaAIBotController>(PawnAI->Controller) : nullptr;
	AFortPlayerState* FortPlayerState = FortAIController ? Cast<AFortPlayerState>(FortAIController->PlayerState) : nullptr;
	if (!FortPlayerState || FortAIController->CustomCharacterPartOverridesBC.Num() > 0)
	{
		return;
	}

	FortPlayerState->ApplyCharacterCustomization(nullptr);
	FortPlayerState->ForceNetUpdate();
}

void FortAthenaAISpawnerDataComponent_CosmeticLoadout::GetLoadout_Implementation(UFortAthenaAISpawnerDataComponent_CosmeticLoadout* __this, FFortAthenaLoadout& OutLoadout)
{
	OutLoadout = __this->CosmeticLoadout;
}

void FortAthenaAISpawnerDataComponent_CosmeticLoadout::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortAthenaAISpawnerDataComponent_CosmeticLoadout::GetDefaultObj()->VTable, 0x56, OnSpawned, Originals::OnSpawned);
	//FMemoryLibrary::VFTHook(UFortAthenaAISpawnerDataComponent_CosmeticLoadout::GetDefaultObj()->VTable, 0x5B, GetLoadout_Implementation);
}