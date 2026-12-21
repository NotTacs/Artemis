#pragma once
#include "CoreMinimal.h"

class FortWeaponItemDefinition
{
public:
	static void OnItemInstanceAdded(UFortWeaponItemDefinition* __this, IFortInventoryOwnerInterface* InventoryOwner, UFortItem* Item, bool bLoadedFromRecord);
	static void LoadModule();
};
