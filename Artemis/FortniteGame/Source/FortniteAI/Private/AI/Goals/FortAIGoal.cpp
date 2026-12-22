#include "pch.h"
#include "../../../Public/AI/Goals/FortAIGoal.h"

bool FortAIGoal::IsValidFor(const FFortAIGoal& __this, const UAIGoalComponent* AIGoalComponent, const UFortAIAssignmentSettings* AssignmentSettings)
{
	if (!AIGoalComponent)
	{
		return false;
	}

	AActor* GoalActor = __this.Actor.Get();
	if (!GoalActor)
	{
		return __this.Location != FVector(MAX_flt);
	}

	if (AIGoalComponent->ShouldIgnoreActor(GoalActor))
	{
		return false;
	}

	if (AssignmentSettings && AssignmentSettings->MaxAIAllowedPerGoal > 0.0f)
	{
		return __this.GoalComponentsAssignedToGoal.Num() < AssignmentSettings->MaxAIAllowedPerGoal || __this.GoalComponentsAssignedToGoal.Contains(const_cast<UAIGoalComponent*>(AIGoalComponent));
	}

	return true;
}