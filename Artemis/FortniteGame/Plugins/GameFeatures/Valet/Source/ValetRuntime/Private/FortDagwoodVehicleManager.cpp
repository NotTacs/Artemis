#include "pch.h"
#include "../Public/FortDagwoodVehicleManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortDagwoodVehicleManager::UpdatePropReplacement(UFortDagwoodVehicleManager* __this)
{
	if (__this->bHasUpdatedPropReplacement || !__this->GetOwner() || !__this->GetOwner()->HasAuthority())
	{
		return;
	}

	__this->bHasUpdatedPropReplacement = true;
}

DEFINE_FUNCTION(FortDagwoodVehicleManager::execUpdatePropReplacement)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	UpdatePropReplacement(static_cast<UFortDagwoodVehicleManager*>(Context));
	P_NATIVE_END;
}

void FortDagwoodVehicleManager::LoadModule()
{
	FMemoryLibrary::ExecHook(UFortDagwoodVehicleManager::StaticClass()->FindFunctionByName(FName(L"UpdatePropReplacement", EFindName::FNAME_Add)), execUpdatePropReplacement);
}