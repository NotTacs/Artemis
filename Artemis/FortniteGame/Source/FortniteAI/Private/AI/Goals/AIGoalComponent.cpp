#include "pch.h"
#include "../../../Public/AI/Goals/AIGoalComponent.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void AIGoalComponent::RegisterForGoalDetection(UAIGoalComponent* __this)
{
	if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
	{
		FortAIGoalManager::RegisterAIForGoalDetection(AIGoalManager, __this);
	}
}

void AIGoalComponent::UnregisterForGoalDetection(UAIGoalComponent* __this)
{
	if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
	{
		if (AIGoalManager->ActiveAIAssignments.Contains(__this))
		{
			FortAIGoalManager::UnregisterAIForGoalDetection(AIGoalManager, __this);
		}
	}
}

void AIGoalComponent::EndPlay(UAIGoalComponent* __this, EEndPlayReason EndPlayReason)
{
	if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
	{
		FortAIGoalManager::OnAIEndPlay(AIGoalManager, __this);
	}

	Originals::EndPlay(__this, EndPlayReason);
}

void AIGoalComponent::LoadModule()
{
	FMemoryLibrary::VFTHook(UAIGoalComponent::GetDefaultObj()->VTable, 0x8B, RegisterForGoalDetection);
	FMemoryLibrary::VFTHook(UAIGoalComponent::GetDefaultObj()->VTable, 0x8C, UnregisterForGoalDetection);
	FMemoryLibrary::VFTHook(UFortAIGoalComponent::GetDefaultObj()->VTable, 0x8B, RegisterForGoalDetection);
	FMemoryLibrary::VFTHook(UFortAIGoalComponent::GetDefaultObj()->VTable, 0x8C, UnregisterForGoalDetection);
	FMemoryLibrary::DetourHook(0x5D48DBC, EndPlay, Originals::EndPlay);
}