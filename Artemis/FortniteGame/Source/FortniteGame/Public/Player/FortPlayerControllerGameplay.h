#pragma once
#include "CoreMinimal.h"

class FortPlayerControllerGameplay
{
private:
	class Originals
	{
	public:
		static inline void (*ServerCreativeToggleFly_Implementation)(AFortPlayerControllerGameplay* __this, bool bEnableOnly);
	};
public:
	static bool CanCreativeFly(AFortPlayerControllerGameplay* __this);
	static void StopCreativeFly(AFortPlayerControllerGameplay* __this);
	static void ServerCreativeToggleFly_Implementation(AFortPlayerControllerGameplay* __this, bool bEnableOnly);
	static UFortWorldItemDefinition* GetCreativeMoveToolDefinition(AFortPlayerControllerGameplay* __this);
	static void SetupCreativeQuickbarOnServer(AFortPlayerControllerGameplay* __this);
	static void SetupCreativeMode(AFortPlayerControllerGameplay* __this);
	static void CleanupCreativeMode(AFortPlayerControllerGameplay* __this);
	static void SetIsCreativeEditModeEnabled(AFortPlayerControllerGameplay* __this, bool bIsEnabled);
	static void OnVerifyAllowedToFly(AFortPlayerControllerGameplay* __this);
	static void LoadModule();
};
