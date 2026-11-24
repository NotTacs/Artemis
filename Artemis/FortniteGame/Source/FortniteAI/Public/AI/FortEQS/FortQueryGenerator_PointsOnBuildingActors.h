#pragma once
#include "CoreMinimal.h"

class FortQueryGenerator_PointsOnBuildingActors
{
private:
	static bool IsActorAllowed(const UFortQueryGenerator_PointsOnBuildingActors* __this, AActor* Actor);
public:
	static void GenerateItems(const UFortQueryGenerator_PointsOnBuildingActors* __this, void* QueryInstance);
	static void LoadModule();
};
