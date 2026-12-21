#include "pch.h"
#include "../../Public/AI/FortAthenaAIBotController.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaAIBotController::GiveInventory(AFortAthenaAIBotController* __this, TArray<FItemAndCount>& ItemList)
{
	if (!__this->HasAuthority())
	{
		return;
	}

	if (!__this->Inventory)
	{
		return;
	}

	TScriptInterface<IFortInventoryOwnerInterface> InventoryOwner = Cast<IFortInventoryOwnerInterface>(__this);

	for (const FItemAndCount& ItemAndCount : ItemList)
	{
		const UFortWorldItemDefinition* WorldItemDefinition = Cast<UFortWorldItemDefinition>(ItemAndCount.Item);
		if (!WorldItemDefinition || ItemAndCount.Count <= 0)
		{
			continue;
		}

		const FGameplayTag& PickaxeTag = UFortGlobals::GameplayTags()->WeaponMeleeImpactPickaxe();
		FGameplayTagContainer ItemTags;
		WorldItemDefinition->GetOwnedGameplayTags(ItemTags);
		if (ItemTags.HasTag(PickaxeTag) && __this->Inventory->FindExistingItemForTag(PickaxeTag, false))
		{
			continue;
		}

		const UFortWorldItem* GivenItem = UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, WorldItemDefinition, ItemAndCount.ItemVariantGuid, ItemAndCount.Count, false, -1, -1, false);

		if (!GivenItem || GivenItem->GetNumberOfSlotsTaken() <= 0)
		{
			if (GivenItem)
			{
				UE_LOG(LogFortInventory, Warning, TEXT("Failed to give item %s to bot %s, item has no slots taken"), *WorldItemDefinition->GetName(), *__this->GetName());
			}
			else
			{
				UE_LOG(LogFortInventory, Warning, TEXT("Failed to give item %s to bot %s"), *WorldItemDefinition->GetName(), *__this->GetName());
			}
			continue;
		}
	}
}

void FortAthenaAIBotController::HandleInventoryLocalUpdate(IFortInventoryOwnerInterface* InventoryOwner, AFortInventory* LocalInventory)
{
	AFortAthenaAIBotController* BotController = Cast<AFortAthenaAIBotController>(InventoryOwner->_getUObject());
	if (!BotController || !LocalInventory || BotController->Inventory != LocalInventory)
	{
		return;
	}

	TMulticastDelegate<void(const TArray<const UFortItem*>&, const TArray<const UFortItem*>&, const TArray<const UFortItem*>&)> Notification;
	TArray<const UFortItem*> AddedItems;
	TArray<const UFortItem*> RemovedItems;
	TArray<const UFortItem*> ChangedItems;
	if (BotController->HasAuthority())
	{
		Notification.AddLambda([&AddedItems, &RemovedItems, &ChangedItems](const TArray<const UFortItem*>& InAddedItems, const TArray<const UFortItem*>& InRemovedItems, const TArray<const UFortItem*>& InChangedItems)
			{
				AddedItems = InAddedItems;
				RemovedItems = InRemovedItems;
				ChangedItems = InChangedItems;
			});
	}

	LocalInventory->SendInventoryChangedNotification(Notification, false);

	for (FFortBotInventoryInfo& SlotItem : BotController->SlotItems)
	{
		if (SlotItem.FortItem && RemovedItems.Contains(SlotItem.FortItem))
		{
			SlotItem.ItemDefinition = nullptr;
			SlotItem.FortItem = nullptr;
			SlotItem.ItemType = EFortItemType::Max_None;
			SlotItem.WeaponType = AFortWeapon::FindWeaponTypeForStats(nullptr);
		}
	}

	TArray<UFortWorldItem*> ReplacedItems;
	for (const UFortItem* AddedItem : AddedItems)
	{
		const UFortWorldItem* WorldItem = Cast<UFortWorldItem>(AddedItem);
		if (!WorldItem || !BotController->IsItemUsingInventorySlot(WorldItem))
		{
			continue;
		}

		int32 InventorySlot = INDEX_NONE;
		bool bIsItemSupported = false;
		if (!BotController->WouldItemFitInBotInventory(WorldItem, InventorySlot, bIsItemSupported) || InventorySlot == INDEX_NONE)
		{
			continue;
		}

		FFortBotInventoryInfo& SlotItem = BotController->SlotItems[InventorySlot];
		if (SlotItem.FortItem)
		{
			ReplacedItems.Add(const_cast<UFortWorldItem*>(SlotItem.FortItem));
		}

		SlotItem.ItemDefinition = const_cast<UFortItemDefinition*>(WorldItem->GetItemDefinition());
		SlotItem.FortItem = const_cast<UFortWorldItem*>(WorldItem);
		SlotItem.ItemType = SlotItem.ItemDefinition->GetItemType();
		SlotItem.WeaponType = AFortWeapon::FindWeaponTypeForStats(SlotItem.ItemDefinition);
	}

	if (AddedItems.Num() > 0)
	{
		BotController->InventoryChangedEvents[0].Broadcast(AddedItems, RemovedItems, ChangedItems);
	}

	if (ChangedItems.Num() > 0)
	{
		BotController->InventoryChangedEvents[1].Broadcast(AddedItems, RemovedItems, ChangedItems);
	}

	if (RemovedItems.Num() > 0)
	{
		BotController->InventoryChangedEvents[2].Broadcast(AddedItems, RemovedItems, ChangedItems);
	}

	if (ReplacedItems.Num() > 0)
	{
		//InventoryOwner->DropItemsAsPickups(ReplacedItems, PlayerBotPawn, nullptr, -1, -1) TODO LATER;
	}
}

void FortAthenaAIBotController::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5ce823c, HandleInventoryLocalUpdate);
}
