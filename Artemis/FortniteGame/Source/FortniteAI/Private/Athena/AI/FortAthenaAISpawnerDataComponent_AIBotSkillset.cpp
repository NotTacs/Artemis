#include "pch.h"
#include "../../../Public/Athena/AI/FortAthenaAISpawnerDataComponent_AIBotSkillset.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaAISpawnerDataComponent_AIBotSkillset::OnSpawned(UFortAthenaAISpawnerDataComponent_AIBotSkillset* __this, APawn* PawnAI)
{
	AFortAthenaAIBotController* BotController = PawnAI ? Cast<AFortAthenaAIBotController>(PawnAI->Controller) : nullptr;
	if (!BotController)
	{
		return;
	}

	const float Skill = __this->GetSkill();
	const TArray<TSubclassOf<UFortAthenaAIBotSkillSet>> SkillSets = __this->GetSkillSets();
	BotController->InitializeSkills(&Skill, &SkillSets);
}

void FortAthenaAISpawnerDataComponent_AIBotSkillset::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortAthenaAISpawnerDataComponent_AIBotSkillset::GetDefaultObj()->VTable, 0x56, OnSpawned);
	FMemoryLibrary::VFTHook(UFortAthenaAISpawnerDataComponent_PlayerBotSkillset::GetDefaultObj()->VTable, 0x56, OnSpawned);
}
