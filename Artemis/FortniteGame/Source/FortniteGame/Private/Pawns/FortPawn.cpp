#include "pch.h"
#include "../../Public/Pawns/FortPawn.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIDirector.h"

void FortPawn::MovingEmoteStopped(AFortPawn* __this)
{
	if (!__this)
		return;
	__this->bMovingEmote = false;
	__this->bMovingEmoteForwardOnly = false;
	__this->bMovingEmoteFollowingOnly = false;
	__this->bMovingEmoteSkipLandingFX = false;
	__this->EmoteWalkSpeed = 0.0f;
}

DEFINE_FUNCTION(FortPawn::execMovingEmoteStopped)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	FortPawn::MovingEmoteStopped(Cast<AFortPawn>(Context));
	P_NATIVE_END;
}

void FortPawn::PossessedBy(AFortPawn* __this, AController* NewController)
{
	const bool bControllerChanged = __this->Controller != NewController;

	Originals::PossessedBy(__this, NewController);

	if (bControllerChanged)
	{
		if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
		{
			FortAIDirector::RegisterPawn(AIDirector, __this);
		}
	}
}

void FortPawn::UnPossessed(AFortPawn* __this)
{
	if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
	{
		FortAIDirector::UnregisterPawn(AIDirector, __this);
	}

	Originals::UnPossessed(__this);
}

void FortPawn::LoadModule()
{
	FMemoryLibrary::DetourHook(0x671C398, PossessedBy, Originals::PossessedBy);
	FMemoryLibrary::DetourHook(0x671FB94, UnPossessed, Originals::UnPossessed);
	FMemoryLibrary::ExecHook(AFortPawn::StaticClass()->FindFunctionByName(FName(L"MovingEmoteStopped", EFindName::FNAME_Add)), execMovingEmoteStopped);
}