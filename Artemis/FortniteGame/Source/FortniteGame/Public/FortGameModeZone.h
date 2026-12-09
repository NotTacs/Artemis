#pragma once
#include "CoreMinimal.h"

class FortGameModeZone
{
private:
	static bool& GetWorldFinishedPostLoad(AFortGameModeZone* __this);
	static TMulticastDelegate<void(const FGameplayTagContainer&)>& GetOnWorldInitPostDataLoad(AFortGameModeZone* __this);
public:
	static FDelegateHandle RegisterOrCallWorldPostDataLoad(AFortGameModeZone* __this, const TDelegate<void(const FGameplayTagContainer&)>& Delegate);
	static void UnregisterWorldPostDataLoad(AFortGameModeZone* __this, const FDelegateHandle& Handle);
	static void OnWorldFinishInitialization_PostLoad(AFortGameModeZone* __this);
	static AFortAIDirector* GetAIDirector(AFortGameModeZone* __this);
	static void CreateAIDirector(AFortGameModeZone* __this);
	static void LoadModule();
};
