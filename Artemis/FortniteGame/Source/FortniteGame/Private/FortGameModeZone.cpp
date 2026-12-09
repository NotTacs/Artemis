#include "pch.h"
#include "../Public/FortGameModeZone.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

bool& FortGameModeZone::GetWorldFinishedPostLoad(AFortGameModeZone* __this)
{
	return *reinterpret_cast<bool*>(reinterpret_cast<uint8*>(__this) + 0xa80);
}

TMulticastDelegate<void(const FGameplayTagContainer&)>& FortGameModeZone::GetOnWorldInitPostDataLoad(AFortGameModeZone* __this)
{
	return *reinterpret_cast<TMulticastDelegate<void(const FGameplayTagContainer&)>*>(reinterpret_cast<uint8*>(__this) + 0xa88);
}

FDelegateHandle FortGameModeZone::RegisterOrCallWorldPostDataLoad(AFortGameModeZone* __this, const TDelegate<void(const FGameplayTagContainer&)>& Delegate)
{
	if (GetWorldFinishedPostLoad(__this))
	{
		Delegate.ExecuteIfBound(__this->GameContextTags);
		return FDelegateHandle();
	}

	return GetOnWorldInitPostDataLoad(__this).Add(Delegate);
}

void FortGameModeZone::UnregisterWorldPostDataLoad(AFortGameModeZone* __this, const FDelegateHandle& Handle)
{
	if (Handle.IsValid())
	{
		GetOnWorldInitPostDataLoad(__this).Remove(Handle);
	}
}

void FortGameModeZone::OnWorldFinishInitialization_PostLoad(AFortGameModeZone* __this)
{
	GetWorldFinishedPostLoad(__this) = true;
	GetOnWorldInitPostDataLoad(__this).Broadcast(__this->GameContextTags);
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