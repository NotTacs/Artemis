#include "pch.h"
#include "../../Public/AI/FortAIAssignment.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\Goals\FortAIGoal.h"

UFortAIAssignment* FortAIAssignment::CreateAssignment(UObject* Outer, UFortAIAssignmentSettings* AssignmentSettings, const FFortAIAssignmentIdentifier& AssignmentIdentifier)
{
	UFortAIAssignment* Assignment = NewObject<UFortAIAssignment>(Outer);
	if (Assignment)
	{
		Assignment->AssignmentSettings = AssignmentSettings;
		Assignment->AssignmentIdentifier.AssignmentType = AssignmentIdentifier.AssignmentType;
		Assignment->AssignmentIdentifier.AssignmentGameplayTags = AssignmentIdentifier.AssignmentGameplayTags;
		Assignment->AssignmentIdentifier.AssignmentTeam = AssignmentIdentifier.AssignmentTeam;
		Assignment->GoalProvider = nullptr;
	}

	return Assignment;
}

bool FortAIAssignment::IsValidFor(UFortAIAssignment* __this, UAIGoalComponent* GoalComponent)
{
	if (!__this->Goals.Num() || !GoalComponent)
	{
		return false;
	}

	if (const UFortAIAssignmentSettings* AssignmentSettings = __this->AssignmentSettings)
	{
		const IGameplayTagAssetInterface* TagInterface = GoalComponent->GetGameplayTagInterface();
		if (!TagInterface || TagInterface->HasAnyMatchingGameplayTagsNative(AssignmentSettings->ProhibitedTags))
		{
			return false;
		}

		if (AssignmentSettings->RequiredTags.GameplayTags.Num() && !TagInterface->HasAnyMatchingGameplayTagsNative(AssignmentSettings->RequiredTags))
		{
			return false;
		}

		if (AssignmentSettings->MaxAIAllowedForAssignment > 0.0f && __this->GoalComponentsOnAssignment.Num() >= AssignmentSettings->MaxAIAllowedForAssignment && !__this->GoalComponentsOnAssignment.Contains(GoalComponent))
		{
			return false;
		}
	}

	for (const FFortAIGoal& Goal : __this->Goals)
	{
		if (AActor* GoalActor = Goal.Actor.Get())
		{
			if (!GoalComponent->ShouldIgnoreActor(GoalActor))
			{
				return true;
			}
		}
		else if (Goal.Location != FVector(MAX_flt))
		{
			return true;
		}
	}

	return false;
}

void FortAIAssignment::AddValidGoalsForAIToEQI(UFortAIAssignment* __this, UAIGoalComponent* AIGoalComponent, FEnvQueryInstance& OutQueryInstanceForValidGoals)
{
	for (const FFortAIGoal& Goal : __this->Goals)
	{
		if (!FortAIGoal::IsValidFor(Goal, AIGoalComponent, __this->AssignmentSettings))
		{
			continue;
		}

		FFortAIAssignmentGoalInfo AssignmentGoalInfo{};
		AssignmentGoalInfo.GoalInfo.Actor = Goal.Actor;
		AssignmentGoalInfo.GoalInfo.Location = Goal.Location;
		AssignmentGoalInfo.GoalInfo.bActorAlwaysPerceived = Goal.bActorAlwaysPerceived;
		AssignmentGoalInfo.Assignment = __this;
		UFortQueryItemType_Goal::AddItemData(OutQueryInstanceForValidGoals, AssignmentGoalInfo);
	}
}

void FortAIAssignment::AddGoalUsingGoalInfo(UFortAIAssignment* __this, const FFortAIGoalInfo& GoalInfo)
{
	if (!GoalInfo.Actor.IsValid() && GoalInfo.Location == FVector(MAX_flt))
	{
		return;
	}

	for (const FFortAIGoal& Goal : __this->Goals)
	{
		if (Goal.Actor == GoalInfo.Actor && Goal.Location == GoalInfo.Location)
		{
			return;
		}
	}

	FFortAIGoal NewGoal{};
	NewGoal.Actor = GoalInfo.Actor;
	NewGoal.Location = GoalInfo.Location;
	NewGoal.bActorAlwaysPerceived = GoalInfo.bActorAlwaysPerceived;
	__this->Goals.Add(NewGoal);
}

void FortAIAssignment::RemoveGoalUsingGoalInfo(UFortAIAssignment* __this, const FFortAIGoalInfo& GoalInfo)
{
	if (!GoalInfo.Actor.IsValid() && GoalInfo.Location == FVector(MAX_flt))
	{
		return;
	}

	for (int32 GoalIndex = 0; GoalIndex < __this->Goals.Num(); GoalIndex++)
	{
		const FFortAIGoal& Goal = __this->Goals[GoalIndex];
		if (Goal.Actor == GoalInfo.Actor && Goal.Location == GoalInfo.Location)
		{
			__this->Goals.RemoveAtSwap(GoalIndex);
			return;
		}
	}
}