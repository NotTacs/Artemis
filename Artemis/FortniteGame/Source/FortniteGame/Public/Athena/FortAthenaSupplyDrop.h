#pragma once
#include "CoreMinimal.h"

class FortAthenaSupplyDrop
{
public:
	static void BeginPlay(AFortAthenaSupplyDrop* __this);
	static void EndPlay(AFortAthenaSupplyDrop* __this, int32 EndPlayReason);
	static void OnLootSpawned(AFortAthenaSupplyDrop* __this);
	DECLARE_FUNCTION(execOnLootSpawned);
	static void LoadModule();
};
