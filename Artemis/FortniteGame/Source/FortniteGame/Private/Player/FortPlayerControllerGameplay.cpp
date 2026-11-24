#include "pch.h"
#include "../../Public/Player/FortPlayerControllerGameplay.h"
#include "../../Public/Items/FortInventoryOwnerInterface.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

UFortWorldItemDefinition* FortPlayerControllerGameplay::GetCreativeMoveToolDefinition(AFortPlayerControllerGameplay* __this)
{
	return FFortAssets::GetAsset(__this->CreativeMoveToolItemDefinition);
}

void FortPlayerControllerGameplay::SetupCreativeQuickbarOnServer(AFortPlayerControllerGameplay* __this)
{
	if (!__this->HasAuthority() || __this->CreativeQuickbarComponent)
	{
		return;
	}

	TSubclassOf<UClass> QuickbarClass = FFortAssets::GetSubclassOf(__this->CreativeQuickbarClass);
	if (!QuickbarClass)
	{
		return;
	}

	__this->CreativeQuickbarComponent = NewObject<UCreativeQuickbarComponent>(__this, QuickbarClass);
	__this->CreativeQuickbarComponent->SetIsReplicated(true);
	__this->CreativeQuickbarComponent->RegisterComponent();

	__this->OnRep_CreativeQuickbarComponent();
}

void FortPlayerControllerGameplay::SetupCreativeMode(AFortPlayerControllerGameplay* __this)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || __this->bIsCreativeModeEnabled)
	{
		return;
	}

	__this->bIsCreativeModeEnabled = true;
	__this->OnRep_IsCreativeModeEnabled();

	__this->OnCreativeMcpProfilePermissionsChanged();
	SetupCreativeQuickbarOnServer(__this);

	TArray<const UFortItem*> ExistingPhones;
	if (__this->FindItemInstancesWithType(EFortItemType::WeaponCreativePhone, &ExistingPhones) == 0)
	{
		if (UFortWorldItemDefinition* PhoneDefinition = GetCreativeMoveToolDefinition(__this))
		{
			TScriptInterface<IFortInventoryOwnerInterface> InventoryOwner = Cast<IFortInventoryOwnerInterface>(__this);
			UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, PhoneDefinition, FGuid(), 1, true, -1, -1, false);
		}
	}

	__this->ClientCreativePhoneCreated();
}

void FortPlayerControllerGameplay::CleanupCreativeMode(AFortPlayerControllerGameplay* __this)
{
	if (__this->GetLocalRole() != ENetRole::ROLE_Authority || !__this->bIsCreativeModeEnabled)
	{
		return;
	}

	__this->CreativeStopFly();
	__this->ClientCreativeStopFly();

	if (__this->bIsCreativeModeratorModeActive)
	{
		__this->ServerSetCreativeModeratorModeActive_Implementation(false);
	}

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		TimerManager->ClearTimer(__this->VerifyAllowedToFlyTimerHandle);
		TimerManager->ClearTimer(__this->VerifyAllowedToBeInvulnerableTimerHandle);
		TimerManager->ClearTimer(__this->VerifyAllowModeratorModeTimerHandle);
	}

	__this->SetIsCreativeQuickbarEnabled(false);
	__this->SetIsCreativeQuickmenuEnabled(false);

	TArray<const UFortItem*> Phones;
	__this->FindItemInstancesWithType(EFortItemType::WeaponCreativePhone, &Phones);

	IFortInventoryOwnerInterface* InventoryOwner = Cast<IFortInventoryOwnerInterface>(__this);
	for (const UFortItem* Phone : Phones)
	{
		if (Phone)
		{
			FortInventoryOwnerInterface::RemoveInventoryItem(InventoryOwner, Phone->GetItemGuid(), -1, true, false);
		}
	}

	__this->bIsCreativeModeEnabled = false;
	__this->OnRep_IsCreativeModeEnabled();
}

void FortPlayerControllerGameplay::SetIsCreativeEditModeEnabled(AFortPlayerControllerGameplay* __this, bool bIsEnabled)
{
	if (bIsEnabled)
	{
		SetupCreativeMode(__this);
	}
	else
	{
		CleanupCreativeMode(__this);
	}
}

bool FortPlayerControllerGameplay::CanCreativeFly(AFortPlayerControllerGameplay* __this)
{
	return __this->bIsCreativeModeEnabled && __this->IsAllowedToFly();
}

void FortPlayerControllerGameplay::StopCreativeFly(AFortPlayerControllerGameplay* __this)
{
	__this->CreativeStopFly();
	__this->ClientCreativeStopFly();
}

void FortPlayerControllerGameplay::ServerCreativeToggleFly_Implementation(AFortPlayerControllerGameplay* __this, bool bEnableOnly)
{
	if (!CanCreativeFly(__this))
	{
		StopCreativeFly(__this);
		return;
	}

	Originals::ServerCreativeToggleFly_Implementation(__this, bEnableOnly);
}

void FortPlayerControllerGameplay::OnVerifyAllowedToFly(AFortPlayerControllerGameplay* __this)
{
	if (!CanCreativeFly(__this))
	{
		StopCreativeFly(__this);
		return;
	}

	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		TimerManager->SetTimer(__this->VerifyAllowedToFlyTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this]()
		{
			OnVerifyAllowedToFly(__this);
		}), UFortGlobals::GetDefaultObj()->FlyVerificationInterval, false);
	}
}

void FortPlayerControllerGameplay::LoadModule()
{
	FMemoryLibrary::Rel32Swap_Lea(0x679BD8D, OnVerifyAllowedToFly);
	FMemoryLibrary::VFTHook(AFortPlayerControllerAthena::GetDefaultObj()->VTable, 0x42B, ServerCreativeToggleFly_Implementation, Originals::ServerCreativeToggleFly_Implementation);
}
