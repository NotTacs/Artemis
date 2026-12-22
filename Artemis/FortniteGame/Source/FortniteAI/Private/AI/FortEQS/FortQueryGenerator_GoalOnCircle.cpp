#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryGenerator_GoalOnCircle.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortQueryGenerator_GoalOnCircle::AddItemDataForCircle(UFortQueryGenerator_GoalOnCircle* __this, uint8* ContextRawData, UEnvQueryItemType* ContextItemType, const TArray<FNavLocation>& Locations, FEnvQueryInstance& OutQueryInstance)
{
	if (!ContextItemType || !ContextItemType->IsA(UFortQueryItemType_Goal::StaticClass()))
	{
		return;
	}

	FFortAIAssignmentGoalInfo ContextGoalInfo = *reinterpret_cast<FFortAIAssignmentGoalInfo*>(ContextRawData);
	if (!__this->bIncludeCenterActorInGeneratedGoals)
	{
		ContextGoalInfo.GoalInfo.Actor.Reset();
	}

	if (__this->OptionalAssignmentSettings)
	{
		UObject* QueryOwner = OutQueryInstance.Owner.Get();
		if (APawn* OwnerPawn = Cast<APawn>(QueryOwner))
		{
			QueryOwner = OwnerPawn->Controller;
		}

		AAIController* AIOwner = Cast<AAIController>(QueryOwner);
		UAIGoalComponent* AIGoalComponent = AIOwner ? Cast<UAIGoalComponent>(AIOwner->GetComponentByClass(UAIGoalComponent::StaticClass())) : nullptr;
		AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(OutQueryInstance.World);
		if (AIGoalComponent && AIGoalManager)
		{
			if (UFortAIAssignment* Assignment = FortAIGoalManager::FindOrCreateAssignmentForGoalComponent(AIGoalManager, __this->OptionalAssignmentIdentifier, AIGoalComponent, __this->OptionalAssignmentSettings))
			{
				ContextGoalInfo.Assignment = Assignment;
			}
		}
	}

	for (const FNavLocation& Location : Locations)
	{
		FFortAIAssignmentGoalInfo AssignmentGoalInfo = ContextGoalInfo;
		AssignmentGoalInfo.GoalInfo.Location = Location.Location;
		UFortQueryItemType_Goal::AddItemData(OutQueryInstance, AssignmentGoalInfo);
	}
}

void FortQueryGenerator_GoalOnCircle::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortQueryGenerator_GoalOnCircle::GetDefaultObj()->VTable, 0x5C, AddItemDataForCircle);
}