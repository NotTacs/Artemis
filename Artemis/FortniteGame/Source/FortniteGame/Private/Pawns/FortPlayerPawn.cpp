#include "pch.h"
#include "../../Public/Pawns/FortPlayerPawn.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortPlayerPawn::PossessedBy(AFortPlayerPawn* __this, AController* NewController)
{
	Originals::PossessedBy(__this, NewController);

	if (__this->Mesh)
	{
		__this->Mesh->bOnlyAllowAutonomousTickPose = false;
	}

	if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
	{
		FortAIGoalManager::NotifyOfNewPlayer(AIGoalManager, __this);
	}
}

void FortPlayerPawn::ServerHoistDBNOPlayer_Implementation(AFortPlayerPawn* __this, AFortPlayerPawn* InDBNOHoistee)
{
	UE_LOG(LogFort, Log, TEXT("Hoising %s, Owner: %s"), *InDBNOHoistee->GetName(), *__this->GetName());
	if (!InDBNOHoistee || InDBNOHoistee == __this || !__this->Controller || __this->bIsDBNO)
	{
		return;
	}

	if (!InDBNOHoistee->CanCarryDBNO(__this->Controller))
	{
		return;
	}

	InDBNOHoistee->HoistDBNOPlayer(__this, EFortDBNOCarryEvent::PickedUp);
}


void FortPlayerPawn::SetHeldObject(AFortPlayerPawn* __this, AActor* InHeldObject)
{
	__this->HeldObject = InHeldObject;

	if (AFortPlayerController* PlayerController = Cast<AFortPlayerController>(__this->Controller))
	{
		PlayerController->bHoldingObject = __this->HeldObject.Get() != nullptr;
	}
}

void FortPlayerPawn::ServerHandlePickupInfo_Implementation(AFortPlayerPawn* __this, AFortPickup* Pickup, FFortPickupRequestInfo Params)
{
	printf(__FUNCTION__"\n");
	if (!Pickup || Pickup->bPickedUp || Params.bIsVisualOnlyPickup)
	{
		return;
	}

	IFortInventoryOwnerInterface* InventoryOwner = Cast<IFortInventoryOwnerInterface>(__this->GetController());
	if (!InventoryOwner || !Pickup->CanGivePickupTo(InventoryOwner))
	{
		UE_LOG(LogFort, Log, TEXT("Pickup %s cannot be given to %s"), *Pickup->GetName(), *__this->GetName());
		return;
	}

	if (Params.bUseRequestedSwap && Params.SwapWithItem.IsValid())
	{
		if (AFortPlayerController* PlayerController = Cast<AFortPlayerController>(__this->GetController()))
		{
			PlayerController->ServerAttemptInventoryDrop(Params.SwapWithItem, -1, false);
		}
	}

	Pickup->SetPickupTarget(__this, Params.FlyTime / __this->PickupSpeedMultiplier, Params.Direction, Params.bPlayPickupSound);
	Pickup->SetPickedUp(true);
}

void FortPlayerPawn::OnCapsuleBeginOverlap(AFortPlayerPawn* __this, AActor* OtherActor)
{
	AFortPickup* Pickup = Cast<AFortPickup>(OtherActor);
	if (!Pickup || !__this->HasAuthority() || __this->IsDBNO())
	{
		return;
	}

	if (!__this->VehicleStateLocal.Vehicle && !__this->CanPerformNativeAction(UFortGlobals::GameplayTags()->ActionPlayerInteractUse()))
	{
		return;
	}

	if (!Pickup->CheckForRePickup(__this) || !Pickup->IsAllowedToAutoPickUpItemOnServer(Cast<AFortPlayerController>(__this->GetController())))
	{
		return;
	}

	FFortPickupRequestInfo Params{};
	Params.FlyTime = Pickup->GetFlyTime();
	Params.Direction = FVector::UpVector;
	Params.bPlayPickupSound = true;
	Params.bIsAutoPickup = true;
	ServerHandlePickupInfo_Implementation(__this, Pickup, Params);
}

DEFINE_FUNCTION(FortPlayerPawn::execOnCapsuleBeginOverlap)
{
	P_GET_OBJECT(UPrimitiveComponent, OverlappedComp);
	P_GET_OBJECT(AActor, OtherActor);
	P_GET_OBJECT(UPrimitiveComponent, OtherComp);
	P_GET_PROPERTY(FIntProperty, OtherBodyIndex);
	P_GET_UBOOL(bFromSweep);
	P_GET_STRUCT_REF(FHitResult, SweepResult);
	P_FINISH;
	P_NATIVE_BEGIN;
	OnCapsuleBeginOverlap(static_cast<AFortPlayerPawn*>(Context), OtherActor);
	P_NATIVE_END;
}

void FortPlayerPawn::UpdateCosmeticLoadout(AFortPlayerPawn* __this)
{
	const FFortAthenaLoadout OldCosmeticLoadout = __this->CosmeticLoadout;
	__this->CosmeticLoadout = __this->BaseCosmeticLoadout;

	TArray<FFortSwapItemAndVariantData> SwapData;
	for (int32 SwapIndex = __this->AppliedSwaps.Num() - 1; SwapIndex >= 0; --SwapIndex)
	{
		const FFortAppliedSwapItemAndVariantData& AppliedSwap = __this->AppliedSwaps[SwapIndex];
		const FFortAppliedSwapItemAndVariantLocalData* LocalData = __this->AppliedSwapsLocalDataMap.Find(AppliedSwap.SwapId);
		if (LocalData && LocalData->SwapState == EFortAppliedSwapItemAndVariantState::Active)
		{
			SwapData.Append(AppliedSwap.SwapData);
		}
	}

	AFortPlayerController* PlayerController = Cast<AFortPlayerController>(__this->Controller);
	__this->CosmeticLoadout.ApplyCosmeticSwaps(SwapData, PlayerController ? PlayerController->AthenaProfile : nullptr);

	if (!(OldCosmeticLoadout == __this->CosmeticLoadout))
	{
		if (AFortPlayerState* FortPlayerState = Cast<AFortPlayerState>(__this->PlayerState))
		{
			FortPlayerState->ApplyCharacterCustomization(__this);
		}
	}

	if (__this->Role == ENetRole::ROLE_Authority && OldCosmeticLoadout != __this->CosmeticLoadout)
	{
		__this->UpdateCharacterCustomization();
	}
}

void FortPlayerPawn::LoadModule()
{
	FMemoryLibrary::DetourHook(0xEC9B0C, UpdateCosmeticLoadout);
	FMemoryLibrary::ExecHook(AFortPlayerPawn::StaticClass()->FindFunctionByName(FName(L"OnCapsuleBeginOverlap", EFindName::FNAME_Add)), execOnCapsuleBeginOverlap);
	FMemoryLibrary::DetourHook(0x6739DD0, PossessedBy, Originals::PossessedBy);
	FMemoryLibrary::VFTHook(AFortPlayerPawn::GetDefaultObj()->VTable, 0x208, ServerHoistDBNOPlayer_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x208, ServerHoistDBNOPlayer_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerPawn::GetDefaultObj()->VTable, 0x220, ServerHandlePickupInfo_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x220, ServerHandlePickupInfo_Implementation);
}