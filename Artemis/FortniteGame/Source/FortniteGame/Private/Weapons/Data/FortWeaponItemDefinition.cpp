#include "pch.h"
#include "../../../Public/Weapons/Data/FortWeaponItemDefinition.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortWeaponItemDefinition::OnItemInstanceAdded(UFortWeaponItemDefinition* __this, IFortInventoryOwnerInterface* InventoryOwner, UFortItem* Item, bool bLoadedFromRecord)
{
	__this->UFortWorldItemDefinition::OnItemInstanceAdded(InventoryOwner, Item, bLoadedFromRecord);

	if (!Item || !InventoryOwner)
	{
		return;
	}

	if (AFortPlayerControllerZone* PlayerController = Cast<AFortPlayerControllerZone>(InventoryOwner->_getUObject()))
	{
		FItemVariantHandle ItemVariantHandle{};
		ItemVariantHandle.Item = const_cast<UFortItemDefinition*>(Item->GetItemDefinition());

		TArray<const UFortItem*> Instances;
		InventoryOwner->FindItemInstancesForDefinition(ItemVariantHandle, Instances);

		if (PlayerController->Role == ENetRole::ROLE_Authority && Instances.Num() == 1 && !__this->AbilitySet.IsNull())
		{
			InventoryOwner->ApplyItemAbilitySet(__this->GetAbilitySet(), Item);
		}
	}

	UFortWorldItem* WorldItem = Cast<UFortWorldItem>(Item);
	if (!bLoadedFromRecord && WorldItem && InventoryOwner->GetNetworkRole() == ENetRole::ROLE_Authority)
	{
		const bool bAlreadyLoaded = WorldItem->ItemEntry.StateValues.ContainsByPredicate([](const FFortItemEntryStateValue& StateValue)
		{
			return StateValue.StateType == EFortItemEntryState::Loaded;
		});

		if (!bAlreadyLoaded)
		{
			WorldItem->SetLoadedAmmo(WorldItem->GetInitialAmmo());
			WorldItem->ItemEntry.SetStateValue<int32>(EFortItemEntryState::Loaded, 1);
		}
	}

	AFortWeapon* CurrentWeapon = InventoryOwner->GetCurrentWeapon();
	if (CurrentWeapon && CurrentWeapon->ItemEntryGuid == Item->GetItemGuid() && InventoryOwner->GetNetworkRole() < ENetRole::ROLE_Authority)
	{
		CurrentWeapon->InitWeapon();
	}
}

void FortWeaponItemDefinition::LoadModule()
{
	FMemoryLibrary::DetourHook(0x697c820, OnItemInstanceAdded);
}
