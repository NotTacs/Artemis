#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryGenerator_Enemies.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortQueryGenerator_Enemies::GenerateItems(UFortQueryGenerator_Enemies* __this, FEnvQueryInstance& QueryInstance)
{
	UObject* QueryOwner = QueryInstance.Owner.Get();
	AFortAIPawn* AIPawn = Cast<AFortAIPawn>(QueryOwner);
	AAIController* AIOwner = AIPawn ? Cast<AAIController>(AIPawn->Controller) : Cast<AAIController>(QueryOwner);
	if (!AIOwner)
	{
		return;
	}

	if (!AIPawn)
	{
		AIPawn = Cast<AFortAIPawn>(AIOwner->Pawn);
	}

	AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(AIOwner->GetWorld());
	UAIGoalComponent* AIGoalComponent = Cast<UAIGoalComponent>(AIOwner->GetComponentByClass(UAIGoalComponent::StaticClass()));
	if (!AIPawn || !AIGoalManager || !AIGoalComponent)
	{
		return;
	}

	if (!__this->bPerceivedEnemiesOnly && !(__this->bSleepCapableAIUsePerceivedEnemiesOnly && AIPawn->bCanSleep))
	{
		if (AIGoalComponent->CanUseNotPerceivedFallbackGoals())
		{
			FortAIGoalManager::GetValidGoalEnemiesForGoalComponentEQI(AIGoalManager, AIGoalComponent, QueryInstance);
		}

		return;
	}

	TArray<AActor*> EnemyList;
	__this->PopulatePerceivedEnemyList(AIGoalManager, AIPawn, AIOwner, AIGoalComponent, EnemyList);

	for (AActor* Enemy : EnemyList)
	{
		if (__this->bIgnoreDBNOPawns)
		{
			const AFortPawn* EnemyPawn = Cast<AFortPawn>(Enemy);
			if (EnemyPawn && EnemyPawn->bIsDBNO)
			{
				continue;
			}
		}

		if (__this->bIgnoreSleepingAIs)
		{
			const AFortAIPawn* EnemyAIPawn = Cast<AFortAIPawn>(Enemy);
			if (EnemyAIPawn && EnemyAIPawn->bIsSleeping)
			{
				continue;
			}
		}

		if (!FortAIGoalManager::HasValidEnemyTags(AIGoalManager, AIGoalComponent, Enemy) || !AIGoalComponent->IsTargetValid(Enemy))
		{
			continue;
		}

		FFortAIAssignmentGoalInfo AssignmentGoalInfo{};
		AssignmentGoalInfo.GoalInfo.Actor = Enemy;
		AssignmentGoalInfo.GoalInfo.Location = FVector(MAX_flt);
		AssignmentGoalInfo.GoalInfo.bActorAlwaysPerceived = false;
		AssignmentGoalInfo.Assignment.Reset();
		UFortQueryItemType_Goal::AddItemData(QueryInstance, AssignmentGoalInfo);
	}
}

void FortQueryGenerator_Enemies::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortQueryGenerator_Enemies::GetDefaultObj()->VTable, 0x58, GenerateItems);
}