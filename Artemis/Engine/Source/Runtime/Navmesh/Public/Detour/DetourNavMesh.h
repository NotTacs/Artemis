#pragma once
#include "CoreMinimal.h"

typedef float dtReal;
typedef uint64 dtTileRef;
typedef uint32 dtStatus;

static const uint32 DT_FAILURE = 1u << 31;

inline bool dtStatusFailed(dtStatus status)
{
	return (status & DT_FAILURE) != 0;
}

enum dtTileFlags
{
	DT_TILE_FREE_DATA = 0x01,
};

struct dtNavMeshParams
{
	dtReal orig[3];
	dtReal tileWidth;
	dtReal tileHeight;
	int maxTiles;
	int maxPolys;
};

struct dtMeshTile
{
	unsigned int salt;
	unsigned int linksFreeList;
	struct dtMeshHeader* header;
	struct dtPoly* polys;
	dtReal* verts;
	struct dtLink* links;
	struct dtPolyDetail* detailMeshes;
	dtReal* detailVerts;
	unsigned char* detailTris;
	struct dtBVNode* bvTree;
	struct dtOffMeshConnection* offMeshCons;
	unsigned char* data;
	int dataSize;
	int flags;
	dtMeshTile* next;
	uint8 dynamicLinksO[0x10];
	unsigned int dynamicFreeListO;
};
static_assert(sizeof(dtMeshTile) == 0x80);

class dtNavMesh
{
public:
	dtStatus addTile(unsigned char* data, int dataSize, int flags, dtTileRef lastRef, dtTileRef* result)
	{
		static dtStatus (*addTileOriginal)(dtNavMesh*, unsigned char*, int, int, dtTileRef, dtTileRef*) = decltype(addTileOriginal)(InSDKUtils::GetImageBase() + 0x7BC50C0);
		return addTileOriginal(this, data, dataSize, flags, lastRef, result);
	}

	const dtNavMeshParams* getParams() const
	{
		return &m_params;
	}

	int getMaxTiles() const
	{
		return m_maxTiles;
	}

	const dtMeshTile* getTile(int i) const
	{
		return &m_tiles[i];
	}

private:
	dtNavMeshParams m_params;
	dtReal m_orig[3];
	dtReal m_tileWidth;
	dtReal m_tileHeight;
	int m_maxTiles;
	int m_tileLutSize;
	int m_tileLutMask;
	unsigned char m_areaCostOrder[64];
	dtMeshTile** m_posLookup;
	dtMeshTile* m_nextFree;
	dtMeshTile* m_tiles;
	unsigned int m_saltBits;
	unsigned int m_tileBits;
	unsigned int m_polyBits;
};
static_assert(sizeof(dtNavMesh) == 0xA8);
