#include "pch.h"
#include "../../Public/AI/FortAIController.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortAIController::OnDamaged(AFortAIController* __this, AFortPawn* InstigatingPawn)
{
	if (InstigatingPawn && __this->GoalActor != InstigatingPawn && __this->AIGoalComponent)
	{
		if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
		{
			FortAIGoalManager::RequestImmediateUpdate(AIGoalManager, __this->AIGoalComponent);
		}
	}

	Originals::OnDamaged(__this, InstigatingPawn);
}

void FortAIController::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5CAC87C, OnDamaged, Originals::OnDamaged);
}