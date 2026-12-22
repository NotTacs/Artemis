#include "pch.h"
#include "../../Public/AI/FortAIDirector.h"

AFortAIDirector* FortAIDirector::GetCurrent(UWorld* World)
{
	if (World)
	{
		if (const AFortGameModeZone* GameMode = Cast<AFortGameModeZone>(World->AuthorityGameMode))
		{
			return GameMode->AIDirector;
		}
	}

	return nullptr;
}

AFortAIDirector* FortAIDirector::GetCurrent(UObject* WorldContextObject)
{
	if (UWorld* World = WorldContextObject->GetWorld())
	{
		return FortAIDirector::GetCurrent(World);
	}

	return nullptr;
}

void FortAIDirector::RegisterPawn(AFortAIDirector* __this, AFortPawn* FortPawn)
{
	if (AFortPlayerPawn* FortPlayerPawn = Cast<AFortPlayerPawn>(FortPawn))
	{
		if (const APlayerState* PlayerState = FortPlayerPawn->PlayerState)
		{
			if (PlayerState->bIsABot)
			{
				if (__this->IsANonPlayerBotPawn(FortPlayerPawn))
				{
					__this->NonPlayerBotPawns.Add(FortPlayerPawn);
				}
				else
				{
					__this->PlayerBotPawns.Add(FortPlayerPawn);
				}
			}
			else
			{
				__this->PlayerPawns.Add(FortPlayerPawn);
			}
		}
	}
	else if (AFortAIPawn* FortAIPawn = Cast<AFortAIPawn>(FortPawn))
	{
		__this->FortAIPawns.Add(FortAIPawn);
	}
}

void FortAIDirector::UnregisterPawn(AFortAIDirector* __this, AFortPawn* FortPawn)
{
	if (AFortPlayerPawn* FortPlayerPawn = Cast<AFortPlayerPawn>(FortPawn))
	{
		if (const APlayerState* PlayerState = FortPlayerPawn->PlayerState)
		{
			if (PlayerState->bIsABot)
			{
				if (__this->IsANonPlayerBotPawn(FortPlayerPawn))
				{
					__this->NonPlayerBotPawns.RemoveSingleSwap(FortPlayerPawn, false);
				}
				else
				{
					__this->PlayerBotPawns.RemoveSingleSwap(FortPlayerPawn, false);
				}
			}
			else
			{
				__this->PlayerPawns.RemoveSingleSwap(FortPlayerPawn, false);
			}
		}
	}
	else if (AFortAIPawn* FortAIPawn = Cast<AFortAIPawn>(FortPawn))
	{
		__this->FortAIPawns.RemoveSingleSwap(FortAIPawn, false);
	}
}

void FortAIDirector::RegisterLODAIPawn(AFortAIDirector* __this, AFortPawn* FortPawn)
{
	if (!FortPawn->SupportAILOD() || __this->LODAIUpdateIdxMap.Contains(FortPawn) || __this->PendingLODAIPawnsToAdd.Contains(FortPawn))
	{
		return;
	}

	__this->PendingLODAIPawnsToAdd.Add(FortPawn);
}

void FortAIDirector::UnregisterLODAIPawn(AFortAIDirector* __this, AFortPawn* FortPawn)
{
	const int32* UpdateIdx = __this->LODAIUpdateIdxMap.Find(FortPawn);
	if (!UpdateIdx)
	{
		__this->PendingLODAIPawnsToAdd.RemoveAll([FortPawn](const AFortPawn* PendingPawn) { return PendingPawn == FortPawn; });
		return;
	}

	const int32 RemovePawnIdx = *UpdateIdx;
	__this->LODAIUpdateIdxMap.Remove(FortPawn);

	if (__this->LODAIUpdateInfos.IsValidIndex(RemovePawnIdx))
	{
		FLODAIUpdateInfo& UpdateInfo = __this->LODAIUpdateInfos[RemovePawnIdx];
		UpdateInfo = FLODAIUpdateInfo();
		UpdateInfo.DisToClosestPlayerSqr = MAX_flt;
		UpdateInfo.LODAISetting.SingleAIUnitCost = -1.0f;
	}

	__this->LODAIUpdateInfosIndicesToRemove.Add(RemovePawnIdx);
}