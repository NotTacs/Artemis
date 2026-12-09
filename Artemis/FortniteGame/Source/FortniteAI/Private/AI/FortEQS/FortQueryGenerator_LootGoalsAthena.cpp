#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryGenerator_LootGoalsAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

bool FortQueryGenerator_LootGoalsAthena::HasAnyMatchingGameplayTagsOnLootElement(const UAthenaAIServiceLoot* AIServiceLoot, const FAILootOctreeElement& LootElement, const FGameplayTagContainer& GameplayTagContainer)
{
	const FGameplayTagCountContainer* TagCountContainer = AIServiceLoot->AILootGameplayTags.Find(LootElement.LootElementId);
	if (!TagCountContainer)
	{
		return false;
	}

	for (const FGameplayTag& Tag : GameplayTagContainer.GameplayTags)
	{
		for (const auto& TagCountPair : TagCountContainer->GameplayTagCountMap)
		{
			if (TagCountPair.Key() == Tag && TagCountPair.Value() > 0)
			{
				return true;
			}
		}
	}

	return false;
}

void FortQueryGenerator_LootGoalsAthena::GenerateItems(UFortQueryGenerator_LootGoalsAthena* __this, FEnvQueryInstance& QueryInstance)
{
	UObject* QueryOwner = QueryInstance.Owner.Get();
	UAthenaAIServiceLoot* AIServiceLoot = UAthenaAIBlueprintLibrary::GetAIServiceLoot(QueryInstance.World);
	AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(QueryInstance.World);
	if (!QueryOwner || !AIServiceLoot || !AIGoalManager)
	{
		return;
	}

	UObject* AIOwnerObject = QueryOwner;
	if (APawn* OwnerPawn = Cast<APawn>(QueryOwner))
	{
		AIOwnerObject = OwnerPawn->Controller;
	}

	AAIController* AIOwner = Cast<AAIController>(AIOwnerObject);
	UAIGoalComponent* AIGoalComponent = AIOwner ? Cast<UAIGoalComponent>(AIOwner->GetComponentByClass(UAIGoalComponent::StaticClass())) : nullptr;
	if (!AIGoalComponent)
	{
		return;
	}

	UFortAIAssignment* Assignment = FortAIGoalManager::FindOrCreateAssignmentForGoalComponent(AIGoalManager, __this->AssignmentIdentifier, AIGoalComponent, __this->AssignmentSettings);
	if (!Assignment)
	{
		return;
	}

	TArray<FVector> ContextLocations;
	QueryInstance.PrepareContext(__this->SearchCenter.Get(), ContextLocations);
	if (!ContextLocations.Num())
	{
		return;
	}

	__this->HorizontalHalfExtents.BindData(QueryOwner, QueryInstance.QueryID);
	__this->VerticalHalfExtents.BindData(QueryOwner, QueryInstance.QueryID);
	const float HorizontalHalfExtent = __this->HorizontalHalfExtents.GetValue();
	const float VerticalHalfExtent = __this->VerticalHalfExtents.GetValue();

	FVector BoxMin = ContextLocations[0];
	FVector BoxMax = ContextLocations[0];
	for (const FVector& ContextLocation : ContextLocations)
	{
		BoxMin.X = FMath::Min(BoxMin.X, ContextLocation.X);
		BoxMin.Y = FMath::Min(BoxMin.Y, ContextLocation.Y);
		BoxMin.Z = FMath::Min(BoxMin.Z, ContextLocation.Z);
		BoxMax.X = FMath::Max(BoxMax.X, ContextLocation.X);
		BoxMax.Y = FMath::Max(BoxMax.Y, ContextLocation.Y);
		BoxMax.Z = FMath::Max(BoxMax.Z, ContextLocation.Z);
	}

	const FVector BoxCenter = FVector((BoxMin.X + BoxMax.X) * 0.5f, (BoxMin.Y + BoxMax.Y) * 0.5f, (BoxMin.Z + BoxMax.Z) * 0.5f);
	const FVector BoxExtent = FVector((BoxMax.X - BoxMin.X) * 0.5f + HorizontalHalfExtent, (BoxMax.Y - BoxMin.Y) * 0.5f + HorizontalHalfExtent, (BoxMax.Z - BoxMin.Z) * 0.5f + VerticalHalfExtent);

	for (const FAILootOctreeNodeElements& NodeElements : AIServiceLoot->LootOctree.TreeElements)
	{
		const FAILootOctreeElement* Elements = NodeElements.GetData();
		for (int32 ElementIndex = 0; ElementIndex < NodeElements.ArrayNum; ElementIndex++)
		{
			const FAILootOctreeElement& LootElement = Elements[ElementIndex];
			const FBoxSphereBounds& Bounds = LootElement.Bounds;
			if (FMath::Abs(Bounds.Origin.X - BoxCenter.X) > Bounds.BoxExtent.X + BoxExtent.X
				|| FMath::Abs(Bounds.Origin.Y - BoxCenter.Y) > Bounds.BoxExtent.Y + BoxExtent.Y
				|| FMath::Abs(Bounds.Origin.Z - BoxCenter.Z) > Bounds.BoxExtent.Z + BoxExtent.Z)
			{
				continue;
			}

			if (__this->bAvailableLootOnly && LootElement.EntryState != 0)
			{
				continue;
			}

			if (__this->BlacklistAILootGameplayTags.GameplayTags.Num() && HasAnyMatchingGameplayTagsOnLootElement(AIServiceLoot, LootElement, __this->BlacklistAILootGameplayTags))
			{
				continue;
			}

			FFortAIAssignmentGoalInfo AssignmentGoalInfo{};
			AssignmentGoalInfo.GoalInfo.Actor = LootElement.LootActor.Get();
			AssignmentGoalInfo.GoalInfo.Location = FVector(MAX_flt);
			AssignmentGoalInfo.GoalInfo.bActorAlwaysPerceived = true;
			AssignmentGoalInfo.Assignment = Assignment;
			UFortQueryItemType_Goal::AddItemData(QueryInstance, AssignmentGoalInfo);
		}
	}
}

void FortQueryGenerator_LootGoalsAthena::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortQueryGenerator_LootGoalsAthena::GetDefaultObj()->VTable, 0x58, GenerateItems);
}