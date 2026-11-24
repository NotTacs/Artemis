#include "pch.h"
#include "../Public/FortAthenaPatrolPathPointProvider.h"
#include "../Public/FortAthenaLivingWorldManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaPatrolPathPointProvider::InitPointProvider(AFortAthenaPatrolPathPointProvider* __this, AFortAthenaPatrolPath* PatrolPath, bool bCopyFiltersTags)
{
	Originals::InitPointProvider(__this, PatrolPath, bCopyFiltersTags);

	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* GameState = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	__this->CachedLivingWorldManager = GameState ? Cast<UFortAthenaLivingWorldManager>(GameState->GetComponentByClass(UFortAthenaLivingWorldManager::StaticClass())) : nullptr;
	if (!__this->CachedGameState)
	{
		__this->CachedGameState = GameState;
	}

	FortAthenaLivingWorldManager::RegisterPointProvider(__this->CachedLivingWorldManager, __this);
}

void FortAthenaPatrolPathPointProvider::PatrolPathBeginPlay(AFortAthenaPatrolPath* __this)
{
	/*SCUFFIUM*/
	Originals::PatrolPathBeginPlay(__this);

	UWorld* World = __this->GetWorld();
	AFortGameStateAthena* GameState = World ? Cast<AFortGameStateAthena>(World->GameState) : nullptr;
	if (!GameState || !GameState->bPlaylistDataIsLoaded || !__this->HasAuthority())
	{
		return;
	}

	const UFortPlaylistAthena* CurrentPlaylist = GameState->CurrentPlaylistInfo.OverridePlaylist ? GameState->CurrentPlaylistInfo.OverridePlaylist : GameState->CurrentPlaylistInfo.BasePlaylist;
	if (!CurrentPlaylist)
	{
		return;
	}

	__this->OnCurrentPlaylistLoaded(CurrentPlaylist->PlaylistName, GameState->GetAthenaPlaylistContextTags());
}

void FortAthenaPatrolPathPointProvider::DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this)
{
	Originals::DisablePointProvider(__this);

	AFortAthenaPatrolPathPointProvider* PointProvider = Cast< AFortAthenaPatrolPathPointProvider>(__this->_getUObject());
	FortAthenaLivingWorldManager::UnregisterPointProvider(PointProvider->CachedLivingWorldManager, PointProvider);
}

bool FortAthenaPatrolPathPointProvider::GetValidLocation(IFortAthenaLivingWorldPointProviderInterface* __this, const FFortAthenaLivingWorldPointProviderFilterRules* FilterRules, FVector* OutPosition, FRotator* OutRotation)
{
	AFortAthenaPatrolPathPointProvider* PointProvider = Cast< AFortAthenaPatrolPathPointProvider>(__this->_getUObject());
	AFortAthenaPatrolPath* PatrolPath = PointProvider->RuntimePatrolPathWeakPtr.Get();
	UWorld* World = PointProvider->GetWorld();
	if (!PatrolPath || !World)
	{
		return false;
	}

	const TArray<AFortAthenaPatrolPoint*>& PatrolPoints = PatrolPath->PatrolPoints;
	if (PatrolPoints.Num() == 0)
	{
		return false;
	}

	
	const int32 StartIndex = UKismetMathLibrary::RandomInteger(PatrolPoints.Num());;
	for (int32 Offset = 0; Offset < PatrolPoints.Num(); Offset++)
	{
		const int32 PointIndex = (StartIndex + Offset) % PatrolPoints.Num();
		AFortAthenaPatrolPoint* PatrolPoint = PatrolPoints[PointIndex];
		if (!PatrolPoint)
		{
			continue;
		}

		FVector Candidate = PatrolPoint->K2_GetActorLocation();
		FRotator CandidateRotation = PatrolPoint->K2_GetActorRotation();
		if (PointProvider->bSpawnOnPatrolPath && PatrolPoints.IsValidIndex(PointIndex + 1) && PatrolPoints[PointIndex + 1])
		{
			const FVector NextLocation = PatrolPoints[PointIndex + 1]->K2_GetActorLocation();
			Candidate = UKismetMathLibrary::VLerp(Candidate, NextLocation, UKismetMathLibrary::RandomFloat());
			if (PointProvider->bAlignOrientationToPath)
			{
				CandidateRotation = UKismetMathLibrary::FindLookAtRotation(Candidate, NextLocation);
			}
		}

		if (FortAthenaLivingWorldManager::IsPointWithinFilterRules(PointProvider->CachedLivingWorldManager, PointProvider->CachedGameState, *FilterRules, Candidate))
		{
			*OutPosition = Candidate;
			*OutRotation = CandidateRotation;
			return true;
		}
	}

	return false;
}

void FortAthenaPatrolPathPointProvider::LoadModule()
{
	FMemoryLibrary::DetourHook(0x536ac6c, InitPointProvider, Originals::InitPointProvider);
	FMemoryLibrary::VFTHook(AFortAthenaPatrolPath::GetDefaultObj()->VTable, 0x6F, PatrolPathBeginPlay, Originals::PatrolPathBeginPlay);
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaPatrolPathPointProvider::GetDefaultObj())->VTable, 0x2, GetValidLocation);
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaPatrolPathPointProvider::GetDefaultObj())->VTable, 0xB, DisablePointProvider, Originals::DisablePointProvider);
}
