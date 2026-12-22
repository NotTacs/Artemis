#pragma once
#include "CoreMinimal.h"

class FortAIGoalManager
{
public:
	static AFortAIGoalManager* GetCurrent(UWorld* World);
	static AFortAIGoalManager* GetCurrent(UObject* WorldContextObject);
	static void RegisterAIForGoalDetection(AFortAIGoalManager* __this, UAIGoalComponent* AIToRegister);
	static void UnregisterAIForGoalDetection(AFortAIGoalManager* __this, UAIGoalComponent* AIToUnregister);
	static void OnAIEndPlay(AFortAIGoalManager* __this, UAIGoalComponent* EndPlayGoalOwner);
	static void RequestImmediateUpdate(AFortAIGoalManager* __this, UAIGoalComponent* AIGoalComponent);
	static void NotifyOfNewPlayer(AFortAIGoalManager* __this, APawn* NewPlayer);
	static bool HasValidEnemyTags(AFortAIGoalManager* __this, const UAIGoalComponent* GoalComponent, const AActor* PossibleEnemy);
	static UFortAIAssignment* FindAssignmentInList(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList);
	static UFortAIAssignment* FindOrCreateAssignmentForGoalComponent(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, UAIGoalComponent* GoalComponent, UFortAIAssignmentSettings* OptionalAssignmentSettings);
	static int32 GetNumberOfTimesGoalIsMarkedForFrustrationDiscouragement(AFortAIGoalManager* __this, UAIGoalComponent* AIGoalComponent, const FFortAIGoalInfo& GoalInfo);
	static void GetValidGoalEnemiesForGoalComponentEQI(AFortAIGoalManager* __this, UAIGoalComponent* GoalComponent, FEnvQueryInstance& OutQueryInstanceForValidGoals);
	static void GetSpecificAssignmentGoalsEQI(AFortAIGoalManager* __this, UFortAIAssignment* Assignment, UAIGoalComponent* GoalComponent, FEnvQueryInstance& OutQueryInstance);
	static void AddGoalToAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const FFortAIGoalInfo& GoalInfo);
	static void AddGoalsToAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const TArray<FFortAIGoalInfo>& GoalInfos);
	static void RemoveGoalFromAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const FFortAIGoalInfo& GoalInfo);
	static void RemoveGoalsFromAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const TArray<FFortAIGoalInfo>& GoalInfos);
	static void RemoveAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, UFortAIEncounterInfo* EncounterInfo);
	static void CreateWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& WorldAssignmentIdentifier, UFortAIAssignmentSettings* AssignmentSettings, TSubclassOf<UFortAIGoalProvider> GoalProvider, FFortAIAssignmentIdentifier& AssignmentIdentifier, EAssignmentCreationResult& CreationResult);
	static void AddGoalToWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const FFortAIGoalInfo& GoalInfo);
	static void AddGoalsToWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<FFortAIGoalInfo>& GoalInfos);
	static void RemoveGoalFromWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const FFortAIGoalInfo& GoalInfo);
	static void RemoveGoalsFromWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<FFortAIGoalInfo>& GoalInfos);
	static void RemoveWorldAssignment(const UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier);
	static DEFINE_FUNCTION(execCreateWorldAssignment);
	static DEFINE_FUNCTION(execAddGoalToWorldAssignment);
	static DEFINE_FUNCTION(execAddGoalsToWorldAssignment);
	static DEFINE_FUNCTION(execRemoveGoalFromWorldAssignment);
	static DEFINE_FUNCTION(execRemoveGoalsFromWorldAssignment);
	static DEFINE_FUNCTION(execRemoveWorldAssignment);
	static void LoadModule();
};