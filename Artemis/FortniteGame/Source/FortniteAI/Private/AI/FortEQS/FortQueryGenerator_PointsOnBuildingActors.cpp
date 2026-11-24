#include "pch.h"
#include "../../../Public/AI/FortEQS/FortQueryGenerator_PointsOnBuildingActors.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

bool FortQueryGenerator_PointsOnBuildingActors::IsActorAllowed(const UFortQueryGenerator_PointsOnBuildingActors* __this, AActor* Actor)
{
	if (!Actor || !IsValid(Actor) || Actor->Class->Name.ToString().find("Tire") != std::string::npos)
	{
		return false;
	}

	const TArray<TSubclassOf<ABuildingActor>>& OptionalSubclasses = __this->ActorLookupFilter.OptionalSubclasses;
	if (OptionalSubclasses.Num() == 0)
	{
		return true;
	}

	for (int32 SubclassIndex = 0; SubclassIndex < OptionalSubclasses.Num(); SubclassIndex++)
	{
		UClass* Subclass = OptionalSubclasses[SubclassIndex].Get();
		if (Subclass && Actor->IsA(Subclass))
		{
			return true;
		}
	}

	return false;
}

void FortQueryGenerator_PointsOnBuildingActors::GenerateItems(const UFortQueryGenerator_PointsOnBuildingActors* __this, void* QueryInstance)
{
	static bool (*FEnvQueryInstance__PrepareContext)(void* __this, UClass* ContextClass, TArray<AActor*>* OutActors) = decltype(FEnvQueryInstance__PrepareContext)(InSDKUtils::GetImageBase() + 0x7cbc794);

	TArray<AActor*> ContextActors;
	FEnvQueryInstance__PrepareContext(QueryInstance, __this->GenerateAround.Get(), &ContextActors);

	const float ExtentXY = __this->BoundingBoxExtentXY.DefaultValue;
	const float ExtentZ = __this->BoundingBoxExtentZ.DefaultValue;
	const int32 MaxGeneratedPoints = __this->MaxGeneratedPoints.DefaultValue;

	TArray<EObjectTypeQuery> ObjectTypes;
	ObjectTypes.Add(EObjectTypeQuery::ObjectTypeQuery1);
	ObjectTypes.Add(EObjectTypeQuery::ObjectTypeQuery2);

	std::vector<FNavLocation> Points;
	for (int32 ContextIndex = 0; ContextIndex < ContextActors.Num(); ContextIndex++)
	{
		AActor* ContextActor = ContextActors[ContextIndex];
		if (!ContextActor)
		{
			continue;
		}

		TArray<AActor*> OverlappingActors;
		UKismetSystemLibrary::BoxOverlapActors(ContextActor, ContextActor->K2_GetActorLocation(), FVector{ ExtentXY, ExtentXY, ExtentZ }, ObjectTypes, ABuildingActor::StaticClass(), {}, &OverlappingActors);

		std::vector<AActor*> Candidates;
		for (int32 ActorIndex = 0; ActorIndex < OverlappingActors.Num(); ActorIndex++)
		{
			if (IsActorAllowed(__this, OverlappingActors[ActorIndex]))
			{
				Candidates.push_back(OverlappingActors[ActorIndex]);
			}
		}
		OverlappingActors.Free();

		for (size_t CandidateIndex = 0; CandidateIndex < Candidates.size() && (MaxGeneratedPoints <= 0 || static_cast<int32>(Points.size()) < MaxGeneratedPoints); CandidateIndex++)
		{
			const size_t SwapIndex = CandidateIndex + static_cast<size_t>(rand()) % (Candidates.size() - CandidateIndex);
			std::swap(Candidates[CandidateIndex], Candidates[SwapIndex]);

			FVector Origin{};
			FVector BoxExtent{};
			Candidates[CandidateIndex]->GetActorBounds(true, &Origin, &BoxExtent, false);

			FNavLocation Point{};
			Point.Location = FVector{ Origin.X, Origin.Y, Origin.Z + BoxExtent.Z };
			Points.push_back(Point);
		}
	}
	ContextActors.Free();

	TArray<FNavLocation> NavLocations;
	if (!Points.empty())
	{
		NavLocations.Append(Points.data(), static_cast<int32>(Points.size()));
	}

	__this->ProjectAndFilterNavPoints(NavLocations, QueryInstance);
	__this->StoreNavPoints(NavLocations, QueryInstance);
	NavLocations.Free();
}

void FortQueryGenerator_PointsOnBuildingActors::LoadModule()
{
	FMemoryLibrary::VFTHook(reinterpret_cast<void**>(InSDKUtils::GetImageBase() + 0x91fafa8), 0x58, GenerateItems);
}
