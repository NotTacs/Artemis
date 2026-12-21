#include "pch.h"
#include "../../../Public/Athena/AI/FortAthenaAISpawnerDataComponent_CosmeticLibrary.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaAISpawnerDataComponent_CosmeticLibrary::GetLoadout_Implementation(UFortAthenaAISpawnerDataComponent_CosmeticLibrary* __this, FFortAthenaLoadout& OutLoadout)
{
	AFortGameModeAthena* GameMode = Cast<AFortGameModeAthena>(UWorld::GetWorld()->AuthorityGameMode);
	if (GameMode && GameMode->CharacterCosmetics.Num() > 0)
	{
		int RandomIndex = FMath::RandRange(0, GameMode->CharacterCosmetics.Num() - 1);
		OutLoadout.Character = Cast<UAthenaCharacterItemDefinition>(GameMode->CharacterCosmetics[RandomIndex]);
	}

	if (!OutLoadout.Character)
	{
		OutLoadout.Character = UObject::StaticLoadObject<UAthenaCharacterItemDefinition>("/Game/Athena/Items/Cosmetics/Characters/CID_001_Athena_Commando_F_Default.CID_001_Athena_Commando_F_Default");
	}

	if (GameMode && GameMode->GliderCosmetics.Num() > 0)
	{
		int RandomIndex = FMath::RandRange(0, GameMode->GliderCosmetics.Num() - 1);
		OutLoadout.Glider = Cast<UAthenaGliderItemDefinition>(GameMode->GliderCosmetics[RandomIndex]);
	}

	if (!OutLoadout.Glider)
	{
		OutLoadout.Glider = UGameDataCosmetics::Get()->DefaultGliderSkin;
	}

	if (GameMode && GameMode->PickaxeCosmetics.Num() > 0)
	{
		int RandomIndex = FMath::RandRange(0, GameMode->PickaxeCosmetics.Num() - 1);
		OutLoadout.Pickaxe = Cast<UAthenaPickaxeItemDefinition>(GameMode->PickaxeCosmetics[RandomIndex]);
	}

	if (!OutLoadout.Pickaxe)
	{
		OutLoadout.Pickaxe = UGameDataCosmetics::Get()->FallbackPickaxe.LoadSynchronus();
	}

	if (GameMode && GameMode->SkyDiveContrailCosmetics.Num() > 0)
	{
		int RandomIndex = FMath::RandRange(0, GameMode->SkyDiveContrailCosmetics.Num() - 1);
		OutLoadout.SkyDiveContrail = Cast<UAthenaSkyDiveContrailItemDefinition>(GameMode->SkyDiveContrailCosmetics[RandomIndex]);
	}

	if (!OutLoadout.SkyDiveContrail)
	{
		OutLoadout.SkyDiveContrail = UGameDataCosmetics::Get()->DefaultContrailEffect;
	}

	if (GameMode && GameMode->BackpackCosmetics.Num() > 0)
	{
		int RandomIndex = FMath::RandRange(0, GameMode->BackpackCosmetics.Num() - 1);
		OutLoadout.Backpack = Cast<UAthenaBackpackItemDefinition>(GameMode->BackpackCosmetics[RandomIndex]);
	}
}

void FortAthenaAISpawnerDataComponent_CosmeticLibrary::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortAthenaAISpawnerDataComponent_CosmeticLibrary::GetDefaultObj()->VTable, 0x5B, GetLoadout_Implementation);
}