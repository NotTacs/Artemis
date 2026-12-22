#pragma once
#include "CoreMinimal.h"

class FortAIGoal
{
public:
	static bool IsValidFor(const FFortAIGoal& __this, const UAIGoalComponent* AIGoalComponent, const UFortAIAssignmentSettings* AssignmentSettings);
};