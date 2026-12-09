#include "pch.h"
#include "../../../Public/Athena/AI/FortAthenaAILODComponent.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIDirector.h"

void FortAthenaAILODComponent::BeginPlay(UFortAthenaAILODComponent* __this)
{
	Originals::BeginPlay(__this);

	if (!__this->CachedFortPawn)
	{
		return;
	}

	if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
	{
		FortAIDirector::RegisterLODAIPawn(AIDirector, __this->CachedFortPawn);
		__this->bIsRegisteredToAIDirector = true;
	}
}

void FortAthenaAILODComponent::EndPlay(UFortAthenaAILODComponent* __this, EEndPlayReason EndPlayReason)
{
	if (__this->bIsRegisteredToAIDirector)
	{
		if (AFortAIDirector* AIDirector = FortAIDirector::GetCurrent(__this->GetWorld()))
		{
			FortAIDirector::UnregisterLODAIPawn(AIDirector, __this->CachedFortPawn);
			__this->bIsRegisteredToAIDirector = false;
		}
	}

	Originals::EndPlay(__this, EndPlayReason);
}

void FortAthenaAILODComponent::LoadModule()
{
	FMemoryLibrary::DetourHook(0x1E42FC4, BeginPlay, Originals::BeginPlay);
	FMemoryLibrary::DetourHook(0x200ECBC, EndPlay, Originals::EndPlay);
}