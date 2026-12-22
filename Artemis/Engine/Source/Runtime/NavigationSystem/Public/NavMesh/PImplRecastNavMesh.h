#pragma once
#include "CoreMinimal.h"

class FPImplRecastNavMesh
{
public:
	class ARecastNavMesh* NavMeshOwner;
	class dtNavMesh* DetourNavMesh;
};
