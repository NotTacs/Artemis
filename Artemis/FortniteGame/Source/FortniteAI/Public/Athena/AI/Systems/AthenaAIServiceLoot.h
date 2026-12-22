#pragma once
#include "CoreMinimal.h"

class AthenaAIServiceLoot
{
public:
	static void UnregisterChestLoot(UAthenaAIServiceLoot* __this, ABuildingContainer* LootActor);
	static void RegisterChestLoot(UAthenaAIServiceLoot* __this, ABuildingContainer* LootActor, const ELootElementState State);
	static void RegisterSupplyDrop(UAthenaAIServiceLoot* __this, AFortAthenaSupplyDrop* SupplyDrop);
	static void UnregisterSupplyDrop(UAthenaAIServiceLoot* __this, AFortAthenaSupplyDrop* SupplyDrop);
};
