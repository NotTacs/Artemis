#include "pch.h"
#include "../Public/FortGameModeZone.h"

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
