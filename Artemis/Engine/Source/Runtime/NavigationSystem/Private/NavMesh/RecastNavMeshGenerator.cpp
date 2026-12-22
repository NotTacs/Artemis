#include "pch.h"
#include "../../Public/NavMesh/RecastNavMeshGenerator.h"
#include "../../Public/NavMesh/RecastNavMesh.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void RecastNavMeshGenerator::Init(FRecastNavMeshGenerator* __this)
{
	Originals::Init(__this);

	if (__this->DestNavMesh && RecastNavMesh::LoadTileCache(__this->DestNavMesh, __this))
	{
		__this->DestNavMesh->OnNavMeshGenerationFinished();
	}
}

void RecastNavMeshGenerator::LoadModule()
{
	FMemoryLibrary::DetourHook(0x7c1d810, Init, Originals::Init);
}
