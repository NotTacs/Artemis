#pragma once
#include "CoreMinimal.h"

class FortAIDirector
{
public:
	static AFortAIDirector* GetCurrent(UWorld* World);
	static AFortAIDirector* GetCurrent(UObject* WorldContextObject);
	static void RegisterPawn(AFortAIDirector* __this, AFortPawn* FortPawn);
	static void UnregisterPawn(AFortAIDirector* __this, AFortPawn* FortPawn);
	static void RegisterLODAIPawn(AFortAIDirector* __this, AFortPawn* FortPawn);
	static void UnregisterLODAIPawn(AFortAIDirector* __this, AFortPawn* FortPawn);
	static void LoadModule();
};