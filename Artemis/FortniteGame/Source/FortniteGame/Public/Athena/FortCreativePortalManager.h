#pragma once
#include "CoreMinimal.h"

class FortCreativePortalManager
{
private:
	class Originals
	{
	public:
		static inline void (*ReleasePortal)(AFortCreativePortalManager* __this, AFortAthenaCreativePortal* PortalToRelease);
	};
public:
	static void ReservePortal(AFortCreativePortalManager* __this, AFortPlayerControllerAthena* PlayerController);
	static void ReleasePortal(AFortCreativePortalManager* __this, AFortAthenaCreativePortal* PortalToRelease);
	static void UpdateAllPortalStatus(AFortCreativePortalManager* __this);
	static void LoadModule();
};