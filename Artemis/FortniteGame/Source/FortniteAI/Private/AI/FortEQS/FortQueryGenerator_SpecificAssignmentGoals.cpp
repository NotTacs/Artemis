#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryGenerator_SpecificAssignmentGoals.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortQueryGenerator_SpecificAssignmentGoals::GenerateItems(UFortQueryGenerator_SpecificAssignmentGoals* __this, FEnvQueryInstance& QueryInstance)
{
	UObject* QueryOwner = QueryInstance.Owner.Get();
	if (APawn* OwnerPawn = Cast<APawn>(QueryOwner))
	{
		QueryOwner = OwnerPawn->Controller;
	}

	AAIController* AIOwner = Cast<AAIController>(QueryOwner);
	if (!AIOwner)
	{
		return;
	}

	UAIGoalComponent* AIGoalComponent = Cast<UAIGoalComponent>(AIOwner->GetComponentByClass(UAIGoalComponent::StaticClass()));
	AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(AIOwner->GetWorld());
	if (!AIGoalComponent || !AIGoalManager)
	{
		return;
	}

	if (__this->AssignmentIdentifier.AssignmentType == EAssignmentType::Encounter && !AIGoalComponent->GetEncounterInfo())
	{
		return;
	}

	UFortAIAssignment* Assignment = FortAIGoalManager::FindOrCreateAssignmentForGoalComponent(AIGoalManager, __this->AssignmentIdentifier, AIGoalComponent, __this->AssignmentSettings);
	FortAIGoalManager::GetSpecificAssignmentGoalsEQI(AIGoalManager, Assignment, AIGoalComponent, QueryInstance);
}

void FortQueryGenerator_SpecificAssignmentGoals::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortQueryGenerator_SpecificAssignmentGoals::GetDefaultObj()->VTable, 0x58, GenerateItems);
}