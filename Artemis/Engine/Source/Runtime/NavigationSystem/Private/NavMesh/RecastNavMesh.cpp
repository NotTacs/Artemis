#include "pch.h"
#include "../../Public/NavMesh/RecastNavMesh.h"
#include "../../Public/NavMesh/PImplRecastNavMesh.h"
#include "../../Public/AI/NavDataGenerator.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Source/Runtime/Core/Public/Misc/Paths.h"
#include "Engine/Source/Runtime/Core/Public/Misc/FileHelper.h"
#include "Engine/Source/Runtime/Core/Public/HAL/FileManager.h"
#include <thread>

FString RecastNavMesh::GetTileCacheFilePath(ARecastNavMesh* NavMesh)
{
	UWorld* World = NavMesh->GetWorld();
	if (!World)
	{
		return FString();
	}

	FString FileName = *World->GetName();
	if (AFortGameStateAthena* GameState = Cast<AFortGameStateAthena>(World->GameState))
	{
		if (UFortPlaylistAthena* Playlist = GameState->CurrentPlaylistInfo.BasePlaylist)
		{
			FileName += TEXT("_") + UKismetStringLibrary::Conv_NameToString(Playlist->PlaylistName);
		}
	}
	FileName += TEXT("_") + NavMesh->GetName() + TEXT(".navcache");

	return FPaths::Combine(FPaths::ProjectSavedDir(), TEXT("NavMeshCache"), FileName);
}

bool RecastNavMesh::LoadTileCache(ARecastNavMesh* NavMesh, FNavDataGenerator* Generator)
{
	FNavMeshTileCacheState& State = TileCacheStates.FindOrAdd(NavMesh);
	State = FNavMeshTileCacheState{ GetTileCacheFilePath(NavMesh) };

	dtNavMesh* DetourNavMesh = NavMesh->RecastNavMeshImpl ? NavMesh->RecastNavMeshImpl->DetourNavMesh : nullptr;
	if (State.FilePath.IsEmpty() || !DetourNavMesh || !IFileManager::Get().FileExists(*State.FilePath))
	{
		return false;
	}

	TArray<uint8> FileData;
	FNavMeshTileCacheHeader Header{};
	if (!FFileHelper::LoadFileToArray(FileData, *State.FilePath) || FileData.Num() < static_cast<int32>(sizeof(Header)))
	{
		UE_LOG(LogNavigation, Warning, TEXT("RecastNavMesh::LoadTileCache: Failed to read %s, rebuilding"), *State.FilePath);
		return false;
	}

	memcpy(&Header, FileData.GetData(), sizeof(Header));
	if (Header.Magic != TileCacheMagic || Header.Version != TileCacheVersion || Header.EngineChangelist != EngineChangelist
		|| memcmp(&Header.Params, DetourNavMesh->getParams(), sizeof(dtNavMeshParams)) != 0)
	{
		UE_LOG(LogNavigation, Warning, TEXT("RecastNavMesh::LoadTileCache: %s does not match %s, rebuilding"), *State.FilePath, *NavMesh->GetName());
		return false;
	}

	Generator->CancelBuild();

	int32 Offset = sizeof(Header);
	int32 NumFailedTiles = 0;
	for (int32 TileIndex = 0; TileIndex < Header.NumTiles; ++TileIndex)
	{
		int32 TileDataSize = 0;
		if (Offset + static_cast<int32>(sizeof(TileDataSize)) > FileData.Num())
		{
			++NumFailedTiles;
			break;
		}

		memcpy(&TileDataSize, FileData.GetData() + Offset, sizeof(TileDataSize));
		Offset += sizeof(TileDataSize);
		if (TileDataSize <= 0 || TileDataSize > FileData.Num() - Offset)
		{
			++NumFailedTiles;
			break;
		}

		unsigned char* TileData = static_cast<unsigned char*>(FMemory::Realloc(nullptr, TileDataSize, 0));
		memcpy(TileData, FileData.GetData() + Offset, TileDataSize);
		Offset += TileDataSize;
		if (dtStatusFailed(DetourNavMesh->addTile(TileData, TileDataSize, DT_TILE_FREE_DATA, 0, nullptr)))
		{
			FMemory::Free(TileData);
			++NumFailedTiles;
		}
	}

	if (NumFailedTiles > 0)
	{
		UE_LOG(LogNavigation, Warning, TEXT("RecastNavMesh::LoadTileCache: %d tiles failed to load from %s, rebuilding"), NumFailedTiles, *State.FilePath);
		IFileManager::Get().Delete(*State.FilePath);
		Generator->RebuildAll();
		return false;
	}

	State.bLoadedFromCache = true;
	UE_LOG(LogNavigation, Log, TEXT("RecastNavMesh::LoadTileCache: Loaded %d tiles for %s from %s"), Header.NumTiles, *NavMesh->GetName(), *State.FilePath);
	return true;
}

void RecastNavMesh::SaveTileCache(ARecastNavMesh* NavMesh, const FString& FilePath)
{
	const dtNavMesh* DetourNavMesh = NavMesh->RecastNavMeshImpl ? NavMesh->RecastNavMeshImpl->DetourNavMesh : nullptr;
	if (!DetourNavMesh)
	{
		return;
	}

	FNavMeshTileCacheHeader Header{ TileCacheMagic, TileCacheVersion, EngineChangelist, *DetourNavMesh->getParams(), 0 };

	TArray<uint8> Buffer;
	Buffer.AddZeroed(sizeof(Header));
	for (int32 TileIndex = 0; TileIndex < DetourNavMesh->getMaxTiles(); ++TileIndex)
	{
		const dtMeshTile* Tile = DetourNavMesh->getTile(TileIndex);
		if (!Tile->header || !Tile->data || Tile->dataSize <= 0)
		{
			continue;
		}

		Buffer.Append(reinterpret_cast<const uint8*>(&Tile->dataSize), sizeof(Tile->dataSize));
		Buffer.Append(Tile->data, Tile->dataSize);
		++Header.NumTiles;
	}

	if (Header.NumTiles <= 0)
	{
		return;
	}

	memcpy(Buffer.GetData(), &Header, sizeof(Header));
	UE_LOG(LogNavigation, Log, TEXT("RecastNavMesh::SaveTileCache: Saving %d tiles for %s to %s"), Header.NumTiles, *NavMesh->GetName(), *FilePath);

	std::thread([Buffer = MoveTemp(Buffer), FilePath]()
	{
		const FString TempFilePath = FilePath + TEXT(".tmp");
		IFileManager::Get().MakeDirectory(*FPaths::GetPath(FilePath), true);
		if (FFileHelper::SaveArrayToFile(Buffer, *TempFilePath))
		{
			IFileManager::Get().Move(*FilePath, *TempFilePath);
		}
	}).detach();
}

void RecastNavMesh::OnNavMeshGenerationFinished(ARecastNavMesh* __this)
{
	FNavMeshTileCacheState* State = TileCacheStates.Find(__this);
	FNavDataGenerator* Generator = __this->NavDataGenerator.Get();
	if (State && !State->bLoadedFromCache && !State->bSaved && !State->FilePath.IsEmpty()
		&& Generator && Generator->GetNumRemaningBuildTasks() == 0 && Generator->GetNumRunningBuildTasks() == 0)
	{
		State->bSaved = true;
		SaveTileCache(__this, State->FilePath);
	}

	Originals::OnNavMeshGenerationFinished(__this);
}

void RecastNavMesh::LoadModule()
{
	FMemoryLibrary::VFTHook(AAthenaNavMesh::GetDefaultObj()->VTable, 0x106, OnNavMeshGenerationFinished, Originals::OnNavMeshGenerationFinished);
	FMemoryLibrary::VFTHook(AAthenaNavMesh_Big::GetDefaultObj()->VTable, 0x106, OnNavMeshGenerationFinished);
}
