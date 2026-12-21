#include "pch.h"
#include "../../Public/Items/FortPickup.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortPickup::NotifyAISystem(AFortPickup* __this, const bool bCeaseRelevant)
{
	if (!__this->HasAuthority())
	{
		return;
	}

	UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this);
	if (!LootService)
	{
		return;
	}

	if (bCeaseRelevant)
	{
		LootService->UnregisterPickupLoot(__this);
	}
	else
	{
		LootService->RegisterPickupLoot(__this);
	}
}

void FortPickup::OnServerStopCallback(AFortPickup* __this, const FHitResult& Hit)
{
	const bool bWasStopped = __this->bServerStoppedSimulation;
	Originals::OnServerStopCallback(__this, Hit);

	if (!bWasStopped && __this->bServerStoppedSimulation)
	{
		NotifyAISystem(__this, false);
	}
}

void FortPickup::SetPickedUp(AFortPickup* __this, bool bInPickedUp)
{
	if (__this->bPickedUp != bInPickedUp)
	{
		__this->bPickedUp = bInPickedUp;

		if (__this->bPickedUp)
		{
			NotifyAISystem(__this, true);
		}
	}
}

DEFINE_FUNCTION(FortPickup::execSetPickedUp)
{
	P_GET_UBOOL(bInPickedUp);
	P_FINISH;
	P_NATIVE_BEGIN;
	SetPickedUp(static_cast<AFortPickup*>(Context), bInPickedUp);
	P_NATIVE_END;
}

void FortPickup::BeginPlay(AFortPickup* __this)
{
	Originals::BeginPlay(__this);
	NotifyAISystem(__this, false);
}

void FortPickup::EndPlay(AFortPickup* __this, int32 EndPlayReason)
{
	NotifyAISystem(__this, true);
	Originals::EndPlay(__this, EndPlayReason);
}

void FortPickup::GivePickupItemsToInventoryOwner(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner)
{
	if (!InventoryOwner)
	{
		return;
	}

	TScriptInterface<IFortInventoryOwnerInterface> Owner;
	Owner.SetObject(InventoryOwner->_getUObject());
	Owner.SetInterface(InventoryOwner);

	if (__this->MultiItemPickupEntries.Num() > 0)
	{
		for (const FFortItemEntry& ItemEntry : __this->MultiItemPickupEntries)
		{
			const UFortWorldItemDefinition* ItemDefinition = Cast<UFortWorldItemDefinition>(ItemEntry.ItemDefinition);
			if (!ItemDefinition || ItemEntry.Count <= 0)
			{
				continue;
			}

			const bool bIsLoaded = ItemEntry.StateValues.ContainsByPredicate([](const FFortItemEntryStateValue& StateValue)
			{
				return StateValue.StateType == EFortItemEntryState::Loaded;
			});

			const UFortWorldItem* GivenItem = UFortKismetLibrary::GiveItemToInventoryOwner(Owner, ItemDefinition, ItemEntry.ItemVariantGuid, ItemEntry.Count, true, ItemEntry.Level, -1, true);
			if (GivenItem && bIsLoaded)
			{
				const_cast<UFortWorldItem*>(GivenItem)->SetLoadedAmmo(ItemEntry.LoadedAmmo);
			}
		}
	}
	else
	{
		FFortItemEntry& ItemEntry = __this->PrimaryPickupItemEntry;
		const UFortWorldItemDefinition* ItemDefinition = Cast<UFortWorldItemDefinition>(ItemEntry.ItemDefinition);
		if (ItemDefinition && ItemEntry.Count > 0)
		{
			const bool bIsLoaded = ItemEntry.StateValues.ContainsByPredicate([](const FFortItemEntryStateValue& StateValue)
			{
				return StateValue.StateType == EFortItemEntryState::Loaded;
			});

			const UFortWorldItem* GivenItem = UFortKismetLibrary::GiveItemToInventoryOwner(Owner, ItemDefinition, ItemEntry.ItemVariantGuid, ItemEntry.Count, true, ItemEntry.Level, -1, true);
			if (GivenItem && bIsLoaded)
			{
				const_cast<UFortWorldItem*>(GivenItem)->SetLoadedAmmo(ItemEntry.LoadedAmmo);
			}
		}
	}
}

void FortPickup::GivePickupTo(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner, bool bDestroyAfterPickup)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (!ensure(InventoryOwner))
	{
		return;
	}
	InventoryOwner->OnPickupPreGiven(__this);
	GivePickupItemsToInventoryOwner(__this, InventoryOwner);
	//OnPickupGivenTo(InventoryOwner) need to reimpl;
	InventoryOwner->OnPickupPostGiven(__this);
	Originals::GivePickupTo(__this, InventoryOwner, bDestroyAfterPickup);
}
void FortPickup::GivePickupToOwner(AFortPickup* __this, IFortInventoryOwnerInterface* InventoryOwner)
{
	InventoryOwner->OnPickupPreGiven(__this);
	GivePickupItemsToInventoryOwner(__this,InventoryOwner);
	//OnPickupGivenTo(InventoryOwner);
	InventoryOwner->OnPickupPostGiven(__this);
}

void FortPickup::LoadModule()
{
	FMemoryLibrary::DetourHook(0x64e2df4, GivePickupTo, Originals::GivePickupTo);
	FMemoryLibrary::DetourHook(0x64e5674, OnServerStopCallback, Originals::OnServerStopCallback);
	FMemoryLibrary::DetourHook(0x11287dc, BeginPlay, Originals::BeginPlay);
	FMemoryLibrary::DetourHook(0x1128678, EndPlay, Originals::EndPlay);
	FMemoryLibrary::ExecHook(AFortPickup::StaticClass()->FindFunctionByName(FName(L"SetPickedUp", EFindName::FNAME_Add)), execSetPickedUp);
	FMemoryLibrary::VFTHook(AFortPickup::GetDefaultObj()->VTable, 0xD9, GivePickupToOwner);
}