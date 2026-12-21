#include "pch.h"
#include "../Public/FortGameModeZone.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

FDelegateHandle FortGameModeZone::RegisterOrCallWorldPostDataLoad(AFortGameModeZone* __this, const TDelegate<void(const FGameplayTagContainer&)>& Delegate)
{
	if (__this->bWorldFinishedPostLoad)
	{
		Delegate.ExecuteIfBound(__this->GameContextTags);
		return FDelegateHandle();
	}

	return __this->OnWorldInitPostDataLoad.Add(Delegate);
}

void FortGameModeZone::UnregisterWorldPostDataLoad(AFortGameModeZone* __this, const FDelegateHandle& Handle)
{
	if (Handle.IsValid())
	{
		__this->OnWorldInitPostDataLoad.Remove(Handle);
	}
}

void FortGameModeZone::OnWorldFinishInitialization_PostLoad(AFortGameModeZone* __this)
{
	__this->bWorldFinishedPostLoad = true;
	__this->OnWorldInitPostDataLoad.Broadcast(__this->GameContextTags);
}

AFortAIDirector* FortGameModeZone::GetAIDirector(AFortGameModeZone* __this)
{
	if (!__this->AIDirector)
	{
		CreateAIDirector(__this);
	}

	return __this->AIDirector;
}

void FortGameModeZone::CreateAIDirector(AFortGameModeZone* __this)
{
	check(__this->GetWorld());

	TSubclassOf<AFortAIDirector> AIDirectorClass = __this->DetermineAIDirectorClass();
	if (AIDirectorClass && AIDirectorClass->IsSubclassOf(AFortAIDirector::StaticClass()))
	{
		__this->AIDirector = __this->GetWorld()->SpawnActor<AFortAIDirector>(AIDirectorClass);
		return;
	}

	__this->AIDirector = __this->GetWorld()->SpawnActor<AFortAIDirector>(AAthenaAIDirector::StaticClass());
	UE_LOG(LogFortAI, Log, TEXT("nullptr AI Director class specified by Game Data; created default AI Director anyway, but some settings may be missing."));
}

void FortGameModeZone::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortGameModeZone::GetDefaultObj()->VTable, 0x19E, CreateAIDirector);
}