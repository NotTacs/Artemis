#pragma once
#include "CoreMinimal.h"

class FortPlayerPawnAthena
{
private:
	class Originals
	{
	public:
		static inline void (*PreReplication)(AFortPlayerPawnAthena* __this, void* ChangedPropertyTracker);
	};
public:
	static void PreReplication(AFortPlayerPawnAthena* __this, void* ChangedPropertyTracker);
	static void SetIsInsideSafeZone(AFortPlayerPawn* __this, const bool bNewValue);
	static void LoadModule();
};