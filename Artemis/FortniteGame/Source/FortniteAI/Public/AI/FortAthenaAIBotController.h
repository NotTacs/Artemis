#pragma once
#include "CoreMinimal.h"

class FortAthenaAIBotController
{
public:
	static void GiveInventory(AFortAthenaAIBotController* __this, TArray<FItemAndCount>& ItemList);
	static void HandleInventoryLocalUpdate(IFortInventoryOwnerInterface* InventoryOwner, AFortInventory* LocalInventory);
	static void LoadModule();
};