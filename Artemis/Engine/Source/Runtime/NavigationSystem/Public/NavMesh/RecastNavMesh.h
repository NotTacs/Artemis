#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/Navmesh/Public/Detour/DetourNavMesh.h"

class RecastNavMesh
{
private:
	class Originals
	{
	public:
		static inline void (*OnNavMeshGenerationFinished)(ARecastNavMesh* __this);
	};

	struct FNavMeshTileCacheHeader
	{
		uint32 Magic;
		uint32 Version;
		uint32 EngineChangelist;
		dtNavMeshParams Params;
		int32 NumTiles;
	};

	struct FNavMeshTileCacheState
	{
		FString FilePath;
		bool bLoadedFromCache = false;
		bool bSaved = false;
	};

	static constexpr uint32 TileCacheMagic = 0x4E4D5443;
	static constexpr uint32 TileCacheVersion = 1;
	static constexpr uint32 EngineChangelist = 18675304;

	static inline TMap<ARecastNavMesh*, FNavMeshTileCacheState> TileCacheStates;

	static FString GetTileCacheFilePath(ARecastNavMesh* NavMesh);
	static void SaveTileCache(ARecastNavMesh* NavMesh, const FString& FilePath);
public:
	static bool LoadTileCache(ARecastNavMesh* NavMesh, class FNavDataGenerator* Generator);
	static void OnNavMeshGenerationFinished(ARecastNavMesh* __this);
	static void LoadModule();
};
