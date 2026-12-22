#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryTest_GoalFrustrationDiscouragement.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortQueryTest_GoalFrustrationDiscouragement::RunTest(UFortQueryTest_GoalFrustrationDiscouragement* __this, FEnvQueryInstance& QueryInstance)
{
	UObject* QueryOwner = QueryInstance.Owner.Get();
	UObject* AIOwnerObject = QueryOwner;
	if (APawn* OwnerPawn = Cast<APawn>(QueryOwner))
	{
		AIOwnerObject = OwnerPawn->Controller;
	}

	AAIController* AIOwner = Cast<AAIController>(AIOwnerObject);
	UAIGoalComponent* AIGoalComponent = AIOwner ? Cast<UAIGoalComponent>(AIOwner->GetComponentByClass(UAIGoalComponent::StaticClass())) : nullptr;
	AFortAIGoalManager* AIGoalManager = AIOwner ? FortAIGoalManager::GetCurrent(AIOwner->GetWorld()) : nullptr;
	if (!AIGoalComponent || !AIGoalManager)
	{
		return;
	}

	__this->FloatValueMin.BindData(QueryOwner, QueryInstance.QueryID);
	const float MinThresholdValue = __this->FloatValueMin.GetValue();
	__this->FloatValueMax.BindData(QueryOwner, QueryInstance.QueryID);
	const float MaxThresholdValue = __this->FloatValueMax.GetValue();
	const float ThresholdRange = MaxThresholdValue - MinThresholdValue;

	const bool bGoalItemType = QueryInstance.ItemType.Get() && QueryInstance.ItemType.Get()->IsSubclassOf(UFortQueryItemType_Goal::StaticClass());

	for (FEnvQueryInstance::FItemIterator It(__this, QueryInstance); It; ++It)
	{
		const uint8* ItemData = It.GetItemData();
		if (!bGoalItemType || !__this->CanProcessItem(ItemData))
		{
			It.ForceItemState(true);
			continue;
		}

		const FFortAIAssignmentGoalInfo& AssignmentGoalInfo = *reinterpret_cast<const FFortAIAssignmentGoalInfo*>(ItemData);
		const int32 NumTimesMarked = FortAIGoalManager::GetNumberOfTimesGoalIsMarkedForFrustrationDiscouragement(AIGoalManager, AIGoalComponent, AssignmentGoalInfo.GoalInfo);
		const float Score = ThresholdRange > 0.0f ? (static_cast<float>(NumTimesMarked) - MinThresholdValue) / ThresholdRange : (NumTimesMarked > 0 ? 1.0f : 0.0f);
		It.SetScore(__this->TestPurpose, __this->FilterType, Score, MinThresholdValue, MaxThresholdValue);
	}
}

void FortQueryTest_GoalFrustrationDiscouragement::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortQueryTest_GoalFrustrationDiscouragement::GetDefaultObj()->VTable, 0x58, RunTest);
}