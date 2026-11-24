#include "pch.h"
#include "../Public/FortVolumeActiveUsers.h"
#include "../Public/Player/FortPlayerControllerGameplay.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortVolumeActiveUsers::EvaluateCreativeToolGrant(APlayerState* PlayerState, AFortVolume* Volume)
{
	AFortPlayerControllerAthena* PlayerController = PlayerState ? Cast<AFortPlayerControllerAthena>(PlayerState->Owner) : nullptr;
	if (!PlayerController || PlayerController->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	FortPlayerControllerGameplay::SetIsCreativeEditModeEnabled(PlayerController, PlayerController->OwnsIslandVolume(Volume));
}

void FortVolumeActiveUsers::RemoveCreativeTools(APlayerState* PlayerState)
{
	AFortPlayerControllerAthena* PlayerController = PlayerState ? Cast<AFortPlayerControllerAthena>(PlayerState->Owner) : nullptr;
	if (!PlayerController || PlayerController->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	FortPlayerControllerGameplay::SetIsCreativeEditModeEnabled(PlayerController, false);
}

void FortVolumeActiveUsers::AddPlayer(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume)
{
	Originals::AddPlayer(__this, PlayerState, Volume);
	EvaluateCreativeToolGrant(PlayerState, Volume);
}

bool FortVolumeActiveUsers::RemovePlayer(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume)
{
	const bool bRemoved = Originals::RemovePlayer(__this, PlayerState, Volume);
	if (bRemoved)
	{
		RemoveCreativeTools(PlayerState);
	}

	return bRemoved;
}

void FortVolumeActiveUsers::LoadModule()
{
	FMemoryLibrary::DetourHook(0x61dd688, AddPlayer, Originals::AddPlayer);
	FMemoryLibrary::DetourHook(0x61fd374, RemovePlayer, Originals::RemovePlayer);
}
