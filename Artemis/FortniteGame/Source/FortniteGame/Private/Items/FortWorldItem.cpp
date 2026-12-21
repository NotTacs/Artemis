#include "pch.h"
#include "../../Public/Items/FortWorldItem.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

bool FortWorldItem::SetLoadedAmmo(UFortWorldItem* __this, int32 NewLoadedAmmo)
{
	if (!__this->GetParentInventory() || __this->GetParentInventory()->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return false;
	}

	__this->bNeedsPersistentUpdate = true;
	__this->ItemEntry.SetLoadedAmmo(NewLoadedAmmo);
	return true;
}

void FortWorldItem::LoadModule()
{
	FMemoryLibrary::VFTHook(UFortWorldItem::GetDefaultObj()->VTable, 0xB8, SetLoadedAmmo);
}
