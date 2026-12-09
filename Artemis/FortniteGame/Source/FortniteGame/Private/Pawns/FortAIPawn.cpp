#include "pch.h"
#include "../../Public/Pawns/FortAIPawn.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIDirector.h"

void FortAIPawn::UnPossessed(AFortAIPawn* __this)
{
	if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
	{
		FortAIDirector::UnregisterPawn(AIDirector, __this);
	}

	Originals::UnPossessed(__this);
}

void FortAIPawn::HandleDeathNotifications(AFortAIPawn* __this)
{
	if (__this->bNeedsDeathNotification)
	{
		if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
		{
			AIDirector->NotifyDied(__this);
		}
	}

	Originals::HandleDeathNotifications(__this);
}

void FortAIPawn::LoadModule()
{
	FMemoryLibrary::DetourHook(0x142A948, HandleDeathNotifications, Originals::HandleDeathNotifications);
	FMemoryLibrary::DetourHook(0x670A018, UnPossessed, Originals::UnPossessed);
}