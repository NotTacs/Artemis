#pragma once
#include "CoreMinimal.h"

class FortAIAssignment
{
public:
	static UFortAIAssignment* CreateAssignment(UObject* Outer, UFortAIAssignmentSettings* AssignmentSettings, const FFortAIAssignmentIdentifier& AssignmentIdentifier);
	static bool IsValidFor(UFortAIAssignment* __this, UAIGoalComponent* GoalComponent);
	static void AddValidGoalsForAIToEQI(UFortAIAssignment* __this, UAIGoalComponent* AIGoalComponent, FEnvQueryInstance& OutQueryInstanceForValidGoals);
	static void AddGoalUsingGoalInfo(UFortAIAssignment* __this, const FFortAIGoalInfo& GoalInfo);
	static void RemoveGoalUsingGoalInfo(UFortAIAssignment* __this, const FFortAIGoalInfo& GoalInfo);
};