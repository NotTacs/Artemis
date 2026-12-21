#pragma once
#include "CoreMinimal.h"

class FortPickup
{
	class Originals
	{
	public:
		static inline void (*GivePickupTo)(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner, bool bDestroyAfterPickup);
		static inline void (*OnServerStopCallback)(AFortPickup* __this, const FHitResult& Hit);
		static inline void (*BeginPlay)(AFortPickup* __this);
		static inline void (*EndPlay)(AFortPickup* __this, int32 EndPlayReason);
	};
public:
	static void NotifyAISystem(AFortPickup* __this, const bool bCeaseRelevant);
	static void OnServerStopCallback(AFortPickup* __this, const FHitResult& Hit);
	static void SetPickedUp(AFortPickup* __this, bool bInPickedUp);
	static void BeginPlay(AFortPickup* __this);
	static void EndPlay(AFortPickup* __this, int32 EndPlayReason);
	DECLARE_FUNCTION(execSetPickedUp);
	static void GivePickupItemsToInventoryOwner(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner);
	static void GivePickupTo(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner, bool bDestroyAfterPickup);
	static void GivePickupToOwner(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner);
	static void LoadModule();
};