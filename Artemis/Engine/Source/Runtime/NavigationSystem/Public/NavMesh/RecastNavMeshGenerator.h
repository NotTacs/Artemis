#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/NavigationSystem/Public/AI/NavDataGenerator.h"

class FRecastNavMeshGenerator : public FNavDataGenerator
{
public:
	uint8 Pad_18[0xD0];
	class ARecastNavMesh* DestNavMesh;
};

class RecastNavMeshGenerator
{
private:
	class Originals
	{
	public:
		static inline void (*Init)(FRecastNavMeshGenerator* __this);
	};
public:
	static void Init(FRecastNavMeshGenerator* __this);
	static void LoadModule();
};
