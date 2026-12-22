#include "pch.h"
#include "../../Public/Athena/FortAthenaSupplyDrop.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "FortniteGame/Source/FortniteAI/Public/Athena/AI/Systems/AthenaAIServiceLoot.h"

void FortAthenaSupplyDrop::BeginPlay(AFortAthenaSupplyDrop* __this)
{
	static void (*ABuildingGameplayActor__BeginPlay)(ABuildingGameplayActor* __this) = decltype(ABuildingGameplayActor__BeginPlay)(InSDKUtils::GetImageBase() + 0x1d7aae4);
	ABuildingGameplayActor__BeginPlay(__this);

	if (__this->GetLocalRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	__this->CachedInStormDespawnTimeInSeconds = __this->InStormDespawnTimeInSeconds.GetValueAtLevel(0);
	if (__this->CachedInStormDespawnTimeInSeconds >= 0.f)
	{
		FTimerManager::Get(__this)->SetTimer(__this->DespawnInStormCheckTimerHandle, FTimerDelegate::CreateUObject(__this, &AFortAthenaSupplyDrop::OnCheckForBeingInStorm), 1.f, true);
	}

	if (__this->HasAuthority())
	{
		if (UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this))
		{
			AthenaAIServiceLoot::RegisterSupplyDrop(LootService, __this);
		}
	}
}

void FortAthenaSupplyDrop::EndPlay(AFortAthenaSupplyDrop* __this, int32 EndPlayReason)
{
	if (FTimerManager* TimerManager = FTimerManager::Get(__this))
	{
		TimerManager->ClearTimer(__this->DespawnInStormCheckTimerHandle);
		TimerManager->ClearTimer(__this->DespawnInStormTimerHandle);
	}

	__this->UnregisterSpecialActor();

	if (__this->HasAuthority())
	{
		if (UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this))
		{
			AthenaAIServiceLoot::UnregisterSupplyDrop(LootService, __this);
		}
	}

	if (__this->LongInteractAudioComponent && __this->LongInteractAudioComponent->IsPlaying())
	{
		__this->LongInteractAudioComponent->FadeOut(1.f, 0.f, EAudioFaderCurve::Linear);
	}

	static void (*ABuildingGameplayActor__EndPlay)(ABuildingGameplayActor* __this, int32 EndPlayReason) = decltype(ABuildingGameplayActor__EndPlay)(InSDKUtils::GetImageBase() + 0x1ae4d6c);
	ABuildingGameplayActor__EndPlay(__this, EndPlayReason);
}

void FortAthenaSupplyDrop::OnLootSpawned(AFortAthenaSupplyDrop* __this)
{
	static void (*OnLootSpawnedOriginal)(AFortAthenaSupplyDrop* __this) = decltype(OnLootSpawnedOriginal)(InSDKUtils::GetImageBase() + 0x1ae4bec);
	OnLootSpawnedOriginal(__this);

	if (__this->HasAuthority())
	{
		if (UAthenaAIServiceLoot* LootService = UAthenaAIBlueprintLibrary::GetAIServiceLoot(__this))
		{
			AthenaAIServiceLoot::UnregisterSupplyDrop(LootService, __this);
		}
	}
}

DEFINE_FUNCTION(FortAthenaSupplyDrop::execOnLootSpawned)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	OnLootSpawned(static_cast<AFortAthenaSupplyDrop*>(Context));
	P_NATIVE_END;
}

void FortAthenaSupplyDrop::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortAthenaSupplyDrop::GetDefaultObj()->VTable, 0x6F, BeginPlay);
	FMemoryLibrary::VFTHook(AFortAthenaSupplyDrop::GetDefaultObj()->VTable, 0x70, EndPlay);
	FMemoryLibrary::ExecHook(AFortAthenaSupplyDrop::StaticClass()->FindFunctionByName(FName(L"OnLootSpawned", EFindName::FNAME_Add)), execOnLootSpawned);
}
