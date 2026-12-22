#include "pch.h"
#include "../../Public/Components/FortHeldObjectComponent.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteGame\Public\Pawns\FortPlayerPawn.h"

void FortHeldObjectComponent::ApplyHeldObjectTags(UFortHeldObjectComponent* __this)
{
	if (AActor* Owner = __this->GetOwner())
	{
		FGameplayTagContainer HeldTags{};
		HeldTags.AddTag(FGameplayTag::RequestGameplayTag(FName(L"Granted.HeldObject.Held", EFindName::FNAME_Add)));
		UAbilitySystemBlueprintLibrary::AddLooseGameplayTags(Owner, HeldTags);
	}
}

void FortHeldObjectComponent::RemoveHeldObjectTags(UFortHeldObjectComponent* __this)
{
	if (AActor* Owner = __this->GetOwner())
	{
		FGameplayTagContainer HeldTags{};
		HeldTags.AddTag(FGameplayTag::RequestGameplayTag(FName(L"Granted.HeldObject.Held", EFindName::FNAME_Add)));
		UAbilitySystemBlueprintLibrary::RemoveLooseGameplayTags(Owner, HeldTags);
	}
}

void FortHeldObjectComponent::SetupOwningPawn(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner)
	{
		return;
	}

	Owner->FlushNetDormancy();

	if (!PlayerPawn)
	{
		ClearOwningPawn(__this);
		return;
	}

	__this->HeldObjectState = EHeldObjectState::Held;
	__this->PreviousOwningPawn = nullptr;
	__this->OwningPawn = PlayerPawn;
	FortPlayerPawn::SetHeldObject(PlayerPawn, Owner);
	ApplyHeldObjectTags(__this);

	Owner->ForceNetUpdate();
	__this->OnHeldObjectOwningPawnChanged.Broadcast(nullptr);

	struct { AActor* HeldObject; } Params{ Owner };
	PlayerPawn->OnHeldObjectPickedUp.Broadcast(&Params);
}

void FortHeldObjectComponent::ClearOwningPawn(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner)
	{
		return;
	}

	Owner->FlushNetDormancy();

	if (__this->OwningPawn)
	{
		FortPlayerPawn::SetHeldObject(__this->OwningPawn, nullptr);

		if (UFortAbilitySystemComponent* AbilitySystemComponent = Cast<UFortAbilitySystemComponent>(UAbilitySystemBlueprintLibrary::GetAbilitySystemComponent(__this->OwningPawn)))
		{
			FGameplayTagContainer HoldAbilityTags{};
			HoldAbilityTags.AddTag(FGameplayTag::RequestGameplayTag(FName(L"Gameplay.Action.Player.HeldObject.Hold", EFindName::FNAME_Add)));
			AbilitySystemComponent->BP_CancelAbilitiesWithTags(HoldAbilityTags);

			FGameplayTagContainer HeldTags{};
			HeldTags.AddTag(FGameplayTag::RequestGameplayTag(FName(L"Granted.HeldObject.Held", EFindName::FNAME_Add)));
			AbilitySystemComponent->RemoveActiveEffectsWithGrantedTags(HeldTags);
		}
	}

	__this->PreviousOwningPawn = __this->OwningPawn;
	__this->OwningPawn = nullptr;
	RemoveHeldObjectTags(__this);

	__this->HeldObjectState = EHeldObjectState::Unheld;
	Owner->ForceNetUpdate();
	__this->OnHeldObjectOwningPawnChanged.Broadcast(nullptr);

	if (AFortPlayerPawn* PreviousPawn = __this->PreviousOwningPawn.Get())
	{
		struct { AActor* HeldObject; } Params{ Owner };
		PreviousPawn->OnHeldObjectDropped.Broadcast(&Params);
	}
}

void FortHeldObjectComponent::AttachToOwningPawn(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	AFortPlayerPawn* PlayerPawn = __this->OwningPawn;
	if (!PlayerPawn || !Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority || Owner->GetAttachParentActor() == PlayerPawn)
	{
		return;
	}

	Owner->ForceNetUpdate();
	PlayerPawn->ForceNetUpdate();
	if (PlayerPawn->Role == ENetRole::ROLE_Authority)
	{
		Owner->SetNetDormancy(ENetDormancy::DORM_Awake);
	}

	Owner->K2_AttachToComponent(PlayerPawn->Mesh, FName(L"weapon_r", EFindName::FNAME_Add), EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, __this->PlayerAttachmentScaleRule, false);
	Owner->K2_AddActorLocalOffset(__this->AttachmentOffset, false, nullptr, false);
	Owner->SetActorHiddenInGame(false);

	__this->OnHeldObjectAttached.Broadcast(nullptr);
}

void FortHeldObjectComponent::DetachFromOwningPawn(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (!__this->PhysicsObjectComponent)
	{
		Owner->SetNetDormancy(ENetDormancy::DORM_DormantAll);
		Owner->FlushNetDormancy();
	}

	Owner->K2_AddActorLocalOffset(FVector(-__this->AttachmentOffset.X, -__this->AttachmentOffset.Y, -__this->AttachmentOffset.Z), false, nullptr, false);
	Owner->K2_DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);

	if (Owner->IsA(APawn::StaticClass()))
	{
		Owner->K2_SetActorRotation(FRotator(0.0, Owner->K2_GetActorRotation().Yaw, 0.0), true);
	}

	Owner->ForceNetUpdate();
}

void FortHeldObjectComponent::ValidateDetachLocation(UFortHeldObjectComponent* __this, FVector& InOutDetachLocation)
{
	AActor* Owner = __this->GetOwner();
	AFortPlayerPawn* PlayerPawn = __this->OwningPawn;
	if (!Owner || !PlayerPawn)
	{
		return;
	}

	TArray<AActor*> ActorsToIgnore;
	ActorsToIgnore.Add(PlayerPawn);
	ActorsToIgnore.Add(Owner);

	FHitResult Hit{};
	if (UKismetSystemLibrary::SphereTraceSingleByProfile(Owner, PlayerPawn->K2_GetActorLocation(), InOutDetachLocation, __this->GetSweptTraceRadius(), FName(L"FortPickup", EFindName::FNAME_Add), false, ActorsToIgnore, EDrawDebugTrace::None, &Hit, true, FLinearColor(), FLinearColor(), 0.0f))
	{
		InOutDetachLocation = Hit.Location;
	}
}

void FortHeldObjectComponent::ApplyMovementHeldObjectData(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner)
	{
		return;
	}

	const FHeldObjectMovementReplicatedData& MovementData = __this->HeldObjectMovementReplicatedData;
	const float GravityScale = UFortScalableFloatUtils::GetValue(__this->HeldObjectThrownData.GravityScale);

	if (__this->GuideProjectileClass && !__this->GuideProjectile && __this->GetOwnerRole() == ENetRole::ROLE_Authority)
	{
		UWorld* World = __this->GetWorld();
		FActorSpawnParameters SpawnParameters{};
		SpawnParameters.Owner = Owner;
		SpawnParameters.Instigator = __this->OwningPawn;
		AFortProjectileBase* Projectile = World ? Cast<AFortProjectileBase>(World->SpawnActor(__this->GuideProjectileClass.Get(), &MovementData.DetachLocation, &MovementData.DetachRotation, SpawnParameters)) : nullptr;
		__this->GuideProjectile = Projectile;
		if (Projectile)
		{
			Owner->K2_AttachToActor(Projectile, FName(), EAttachmentRule::SnapToTarget, EAttachmentRule::SnapToTarget, __this->PlayerAttachmentScaleRule, false);
			Owner->K2_AddActorLocalOffset(__this->GuideAttachLocationOffset, false, nullptr, false);
			Owner->K2_AddActorLocalRotation(__this->GuideAttachRotationOffset, false, nullptr, false);
			Owner->SetActorHiddenInGame(false);
			Owner->ForceNetUpdate();

			Projectile->SetGravityScale(GravityScale);
			if (UProjectileMovementComponent* GuideMovement = Projectile->ProjectileMovementComponent)
			{
				GuideMovement->Velocity = MovementData.MovementVelocity;
				GuideMovement->OnProjectileStop.AddUnique(__this, FName(L"GuideProjectileStopped", EFindName::FNAME_Add));
			}

			if (UFortWaterInteractionComponent* WaterInteraction = Cast<UFortWaterInteractionComponent>(Projectile->GetComponentByClass(UFortWaterInteractionComponent::StaticClass())))
			{
				WaterInteraction->OnEnterWaterEvent.AddUnique(__this, FName(L"ThrownObjectEnteredWater", EFindName::FNAME_Add));
			}

			__this->OnHeldObjectGuideProjectileStarted.Broadcast(nullptr);
			return;
		}
	}

	if (__this->GuideProjectile)
	{
		return;
	}

	Owner->K2_SetActorLocation(MovementData.DetachLocation, false, nullptr, true);

	if (UProjectileMovementComponent* MovementComponent = __this->ProjectileMovementComponent)
	{
		MovementComponent->ProjectileGravityScale = GravityScale;
		if (__this->GetOwnerRole() == ENetRole::ROLE_Authority)
		{
			MovementComponent->Velocity = MovementData.MovementVelocity;
		}
	}
	else if (__this->PhysicsObjectComponent && __this->GetOwnerRole() == ENetRole::ROLE_Authority)
	{
		__this->PhysicsObjectComponent->WakeUp();
		UFortPhysicsSimulationLibrary::AddPhysicsImpulse(Owner, MovementData.MovementVelocity, FName(), true);
		if (__this->bApplyAngularImpulseOnThrow)
		{
			const float AngularStrength = __this->ThrowAngularImpulseRange.X + (__this->ThrowAngularImpulseRange.Y - __this->ThrowAngularImpulseRange.X) * (static_cast<float>(rand()) / RAND_MAX);
			const FVector AngularDirection = UKismetMathLibrary::RandomUnitVector();
			UFortPhysicsSimulationLibrary::AddPhysicsAngularImpulse(Owner, FVector(AngularDirection.X * AngularStrength, AngularDirection.Y * AngularStrength, AngularDirection.Z * AngularStrength), FName(), true);
		}
	}
}

void FortHeldObjectComponent::DropHeldObject(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || Owner->Role != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (__this->HeldObjectState == EHeldObjectState::HeldInVehicle)
	{
		DropObjectHeldInVehicle(__this);
		return;
	}

	AFortPlayerPawn* DroppingPawn = __this->OwningPawn;
	if (!DroppingPawn)
	{
		return;
	}

	FVector DropLocation = Owner->K2_GetActorLocation();
	ValidateDetachLocation(__this, DropLocation);

	FVector DropVelocity = DroppingPawn->GetVelocity();
	if (DropVelocity.IsNearlyZero())
	{
		DropVelocity = FVector(0.0, 0.0, -100.0);
	}

	__this->HeldObjectMovementReplicatedData.RepIncrement++;
	__this->HeldObjectMovementReplicatedData.DetachLocation = DropLocation;
	__this->HeldObjectMovementReplicatedData.DetachRotation = Owner->K2_GetActorRotation();
	__this->HeldObjectMovementReplicatedData.MovementVelocity = DropVelocity;

	UnequipBackingWeapon(__this, DroppingPawn);
	DetachFromOwningPawn(__this);
	ClearOwningPawn(__this);
	__this->HeldObjectState = EHeldObjectState::Dropped;

	if (__this->ProjectileMovementComponent)
	{
		__this->ProjectileMovementComponent->OnProjectileStop.AddUnique(__this, FName(L"ThrownObjectStopped", EFindName::FNAME_Add));
	}

	ApplyMovementHeldObjectData(__this);

	__this->bDroppedFromWeaponSwap = false;
	Owner->ForceNetUpdate();
	__this->OnHeldObjectDropped.Broadcast(nullptr);
}

void FortHeldObjectComponent::DropObjectHeldInVehicle(UFortHeldObjectComponent* __this)
{
	if (__this->GetOwnerRole() != ENetRole::ROLE_Authority || __this->HeldObjectState != EHeldObjectState::HeldInVehicle)
	{
		return;
	}

	if (__this->OwningPawn)
	{
		__this->OwningPawn->OnVehicleStateChangedEvent.RemoveAll(__this);
	}

	__this->HeldObjectState = EHeldObjectState::Held;
	DropHeldObject(__this);
}

bool FortHeldObjectComponent::EquipBackingWeapon(UFortHeldObjectComponent* __this)
{
	UFortWeaponItemDefinition* WeaponItemDefinition = Cast<UFortWeaponItemDefinition>(__this->EquippedWeaponItemDefinition.Get());
	if (!WeaponItemDefinition || !__this->OwningPawn || !__this->OwningPawn->Controller || __this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return false;
	}

	TScriptInterface<IFortInventoryOwnerInterface> InventoryOwner = Cast<IFortInventoryOwnerInterface>(__this->OwningPawn->Controller);
	if (!InventoryOwner.GetInterface())
	{
		return false;
	}

	UFortWorldItem* WeaponItem = const_cast<UFortWorldItem*>(UFortKismetLibrary::GiveItemToInventoryOwner(InventoryOwner, WeaponItemDefinition, FGuid(), 1, false, -1, -1, false));
	if (!WeaponItem)
	{
		return false;
	}

	__this->GrantedWeaponItem = WeaponItem;

	AFortWeapon* Weapon = __this->OwningPawn->EquipWeaponDefinition(WeaponItemDefinition, WeaponItem->GetItemGuid(), WeaponItem->GetTrackerGuid(), false);
	if (!Weapon)
	{
		InventoryOwner->RemoveInventoryItem(WeaponItem->GetItemGuid(), 1, false, false);
		__this->GrantedWeaponItem = nullptr;
		return false;
	}

	__this->GrantedWeapon = Weapon;

	const int32 ClipSize = Weapon->GetBulletsPerClip();
	if (ClipSize > 0)
	{
		Weapon->AmmoCount = ClipSize;
		WeaponItem->ItemEntry.LoadedAmmo = ClipSize;
		if (AFortInventory* Inventory = InventoryOwner->GetWorldInventory())
		{
			if (FFortItemEntry* ItemEntry = Inventory->GetReplicatedItemEntry(WeaponItem->GetItemGuid()))
			{
				ItemEntry->LoadedAmmo = ClipSize;
				Inventory->Inventory.MarkItemDirty(*ItemEntry);
			}
		}
	}

	__this->OwningPawn->OnWeaponUnEquippedDelegate.AddUnique(__this, FName(L"OnWeaponUnequipped", EFindName::FNAME_Add));

	return true;
}

void FortHeldObjectComponent::GuideProjectileStopped(UFortHeldObjectComponent* __this, const FHitResult& ImpactResult)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || Owner->Role != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (AFortProjectileBase* StoppedProjectile = __this->GuideProjectile)
	{
		if (UProjectileMovementComponent* GuideMovement = StoppedProjectile->ProjectileMovementComponent)
		{
			GuideMovement->OnProjectileStop.Remove(__this, FName(L"GuideProjectileStopped", EFindName::FNAME_Add));
		}

		if (Owner->GetAttachParentActor() == StoppedProjectile)
		{
			Owner->K2_DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
		}

		if (Owner->IsA(APawn::StaticClass()))
		{
			Owner->K2_SetActorRotation(FRotator(0.0, Owner->K2_GetActorRotation().Yaw - __this->GuideAttachRotationOffset.Yaw, 0.0), true);
		}

		Owner->FlushNetDormancy();
		__this->GuideProjectile = nullptr;
		StoppedProjectile->K2_DestroyActor();
	}

	__this->OnHeldObjectGuideProjectileStopped.Broadcast(nullptr);

	ThrownObjectStopped(__this, ImpactResult);
}

void FortHeldObjectComponent::HandleGuideProjectileDestroyed(UFortHeldObjectComponent* __this, AActor* DestroyedActor)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || !DestroyedActor || DestroyedActor != __this->GuideProjectile)
	{
		return;
	}

	if (Owner->GetAttachParentActor() == DestroyedActor)
	{
		Owner->K2_DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
	}

	Owner->FlushNetDormancy();
	__this->GuideProjectile = nullptr;

	if (Owner->Role == ENetRole::ROLE_Authority)
	{
		__this->OnHeldObjectGuideProjectileStopped.Broadcast(nullptr);

		FHitResult LandedHit(Owner, nullptr, Owner->K2_GetActorLocation(), FVector(0.0, 0.0, 1.0));
		ThrownObjectStopped(__this, LandedHit);
	}
}

void FortHeldObjectComponent::HandleOwnerAsBuildingActorDestroyed(UFortHeldObjectComponent* __this,
	AActor* DamagedActor, float Damage, AController* InstigatedBy, AActor* DamageCauser, FVector HitLocation, UPrimitiveComponent* FHitComponent,
	FName BoneName, FVector Momentum)
{
	HandleOwnerDestroyed(__this, DamagedActor);
}

void FortHeldObjectComponent::HandleOwnerDestroyed(UFortHeldObjectComponent* __this, AActor* DestroyedActor)
{
	if (__this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	UKismetSystemLibrary::K2_ClearAndInvalidateTimerHandle(__this, __this->CheckForTouchingPawnsTimerHandle);

	if (AFortPlayerPawn* HoldingPawn = __this->OwningPawn)
	{
		HoldingPawn->OnVehicleStateChangedEvent.RemoveAll(__this);
		UnequipBackingWeapon(__this, HoldingPawn);
		DetachFromOwningPawn(__this);
		ClearOwningPawn(__this);
		__this->HeldObjectState = EHeldObjectState::Dropped;
		__this->OnHeldObjectDropped.Broadcast(nullptr);
	}

	if (__this->GuideProjectile)
	{
		__this->GuideProjectile->K2_DestroyActor();
		__this->GuideProjectile = nullptr;
	}

	__this->OnHeldObjectDestroy.Broadcast(nullptr);
}

void FortHeldObjectComponent::HoldObjectInVehicle(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	AFortPlayerPawn* PlayerPawn = __this->OwningPawn;
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority || !PlayerPawn || !__this->bAllowObjectToBeHeldInVehicle || __this->HeldObjectState != EHeldObjectState::Held)
	{
		return;
	}

	if (!PlayerPawn->GetVehicleActor())
	{
		return;
	}

	Owner->FlushNetDormancy();

	UnequipBackingWeapon(__this, PlayerPawn);
	__this->HeldObjectState = EHeldObjectState::HeldInVehicle;

	Owner->ForceNetUpdate();

	struct { UFortHeldObjectComponent* HeldObject; } Params{ __this };
	__this->OnHeldObjectMovedToVehicle.Broadcast(&Params);
}

void FortHeldObjectComponent::OnThrowComplete(UFortHeldObjectComponent* __this)
{
	if (__this->GetOwnerRole() != ENetRole::ROLE_Authority || __this->OwningPawn)
	{
		return;
	}

	if (__this->GrantedWeapon.Get() || __this->GrantedWeaponItem.Get())
	{
		UnequipBackingWeapon(__this, __this->GetInstigator());
	}
}

void FortHeldObjectComponent::OnWeaponUnequipped(UFortHeldObjectComponent* __this)
{
	if (!__this->OwningPawn || __this->HeldObjectState != EHeldObjectState::Held || __this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	AFortWeapon* Weapon = __this->GrantedWeapon.Get();
	if (Weapon && __this->OwningPawn->CurrentWeapon == Weapon)
	{
		return;
	}

	__this->bDroppedFromWeaponSwap = true;
	DropHeldObject(__this);
}

void FortHeldObjectComponent::PickupHeldObject(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || !PlayerPawn || __this->GetOwnerRole() != ENetRole::ROLE_Authority || !__this->CanInteract(PlayerPawn))
	{
		return;
	}

	if (__this->GuideProjectile)
	{
		Owner->K2_DetachFromActor(EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld, EDetachmentRule::KeepWorld);
		__this->GuideProjectile->K2_DestroyActor();
		__this->GuideProjectile = nullptr;
	}

	if (__this->ProjectileMovementComponent)
	{
		__this->ProjectileMovementComponent->OnProjectileStop.Remove(__this, FName(L"ThrownObjectStopped", EFindName::FNAME_Add));
		__this->ProjectileMovementComponent->StopMovementImmediately();
	}

	__this->ObjectPickupRotation = FRotator(0.0, FRotator::NormalizeAxis(Owner->K2_GetActorRotation().Yaw - PlayerPawn->K2_GetActorRotation().Yaw), 0.0);

	__this->bDroppedFromWeaponSwap = false;

	SetupOwningPawn(__this, PlayerPawn);
	__this->HeldObjectState = EHeldObjectState::Held;

	__this->TurnOffCollisionSettings();

	EquipBackingWeapon(__this);
	AttachToOwningPawn(__this);

	Owner->ForceNetUpdate();
	__this->OnHeldObjectPickedUp.Broadcast(nullptr);
}

void FortHeldObjectComponent::PlaceHeldObject(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority || !__this->OwningPawn || __this->HeldObjectState != EHeldObjectState::Held)
	{
		return;
	}

	FHitResult PlacementHit{};
	if (!__this->PerformPlacementTrace(PlacementHit))
	{
		DropHeldObject(__this);
		return;
	}

	AFortPlayerPawn* PlacingPawn = __this->OwningPawn;

	UnequipBackingWeapon(__this, PlacingPawn);
	DetachFromOwningPawn(__this);

	Owner->K2_SetActorLocation(PlacementHit.Location, false, nullptr, true);
	__this->ClampPlacementRotation(Owner);

	ClearOwningPawn(__this);
	__this->HeldObjectState = EHeldObjectState::Placed;

	if (__this->GuideProjectileClass)
	{
		__this->HeldObjectMovementReplicatedData.RepIncrement++;
		__this->HeldObjectMovementReplicatedData.DetachLocation = PlacementHit.Location;
		__this->HeldObjectMovementReplicatedData.DetachRotation = Owner->K2_GetActorRotation();
		__this->HeldObjectMovementReplicatedData.MovementVelocity = FVector();
		ApplyMovementHeldObjectData(__this);
	}

	if (__this->PhysicsObjectComponent)
	{
		__this->PhysicsObjectComponent->WakeUp();
	}

	Owner->ForceNetUpdate();
	__this->OnHeldObjectPlaced.Broadcast(nullptr);
}

void FortHeldObjectComponent::RemoveHeldObjectFromVehicle(UFortHeldObjectComponent* __this)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (__this->OwningPawn)
	{
		__this->OwningPawn->OnVehicleStateChangedEvent.RemoveAll(__this);
	}

	if (__this->HeldObjectState != EHeldObjectState::HeldInVehicle)
	{
		return;
	}

	Owner->FlushNetDormancy();
	__this->HeldObjectState = EHeldObjectState::Held;

	if (!__this->OwningPawn)
	{
		__this->HeldObjectState = EHeldObjectState::Unheld;
		Owner->ForceNetUpdate();
		return;
	}

	EquipBackingWeapon(__this);
	AttachToOwningPawn(__this);

	Owner->ForceNetUpdate();
}

void FortHeldObjectComponent::ThrowHeldObject(UFortHeldObjectComponent* __this, const FVector& DetachLocation, const FRotator& ThrowDirection)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority || !__this->OwningPawn || __this->HeldObjectState != EHeldObjectState::Held)
	{
		return;
	}

	AFortPlayerPawn* ThrowingPawn = __this->OwningPawn;

	FVector ValidatedDetachLocation = DetachLocation;
	ValidateDetachLocation(__this, ValidatedDetachLocation);

	const FVector ThrowVector = ThrowDirection.Vector();
	const float ThrowSpeed = __this->GetMaxSpeed();

	__this->HeldObjectMovementReplicatedData.RepIncrement++;
	__this->HeldObjectMovementReplicatedData.DetachLocation = ValidatedDetachLocation;
	__this->HeldObjectMovementReplicatedData.DetachRotation = ThrowDirection;
	__this->HeldObjectMovementReplicatedData.MovementVelocity = FVector(ThrowVector.X * ThrowSpeed, ThrowVector.Y * ThrowSpeed, ThrowVector.Z * ThrowSpeed);

	UnequipBackingWeapon(__this, ThrowingPawn);
	DetachFromOwningPawn(__this);
	ClearOwningPawn(__this);
	__this->HeldObjectState = EHeldObjectState::Thrown;

	if (__this->ProjectileMovementComponent)
	{
		__this->ProjectileMovementComponent->OnProjectileStop.AddUnique(__this, FName(L"ThrownObjectStopped", EFindName::FNAME_Add));
	}

	ApplyMovementHeldObjectData(__this);

	Owner->ForceNetUpdate();
	__this->OnHeldObjectThrown.Broadcast(nullptr);
}

void FortHeldObjectComponent::ThrownObjectEnteredWater(UFortHeldObjectComponent* __this,
	AFortWaterBodyActor* WaterBody, UFortWaterInteractionComponent* WaterInteractionComponent, bool bIsFirstBody)
{
	if (__this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	__this->OnHeldObjectEnteredWater.Broadcast(nullptr);

	if (AFortProjectileBase* Projectile = __this->GuideProjectile)
	{
		FHitResult WaterHit(Projectile, nullptr, Projectile->K2_GetActorLocation(), FVector(0.0, 0.0, 1.0));
		GuideProjectileStopped(__this, WaterHit);
	}
}

void FortHeldObjectComponent::ThrownObjectStopped(UFortHeldObjectComponent* __this, const FHitResult& ImpactResult)
{
	AActor* Owner = __this->GetOwner();
	if (!Owner || __this->GetOwnerRole() != ENetRole::ROLE_Authority)
	{
		return;
	}

	if (__this->ProjectileMovementComponent)
	{
		__this->ProjectileMovementComponent->OnProjectileStop.Remove(__this, FName(L"ThrownObjectStopped", EFindName::FNAME_Add));
	}

	if (__this->OwningPawn || (__this->HeldObjectState != EHeldObjectState::Thrown && __this->HeldObjectState != EHeldObjectState::Dropped))
	{
		return;
	}

	Owner->FlushNetDormancy();
	Owner->ForceNetUpdate();

	if (__this->HeldObjectState == EHeldObjectState::Thrown)
	{
		__this->OnHeldObjectThrownLanded.Broadcast(nullptr);
	}
}

void FortHeldObjectComponent::UnequipBackingWeapon(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn)
{
	if (!PlayerPawn || PlayerPawn->Role != ENetRole::ROLE_Authority)
	{
		__this->GrantedWeapon = nullptr;
		__this->GrantedWeaponItem = nullptr;
		return;
	}

	PlayerPawn->OnWeaponUnEquippedDelegate.Remove(__this, FName(L"OnWeaponUnequipped", EFindName::FNAME_Add));

	bool bGrantedWeaponWasCurrent = false;
	if (AFortWeapon* Weapon = __this->GrantedWeapon.Get())
	{
		if (PlayerPawn->CurrentWeapon == Weapon)
		{
			bGrantedWeaponWasCurrent = true;
			PlayerPawn->RemoveAbilityWeapon(Weapon);
		}
		else
		{
			Weapon->SetLifeSpan(3.0f);
		}
	}
	__this->GrantedWeapon = nullptr;

	if (UFortWorldItem* WeaponItem = __this->GrantedWeaponItem.Get())
	{
		TScriptInterface<IFortInventoryOwnerInterface> InventoryOwner = Cast<IFortInventoryOwnerInterface>(PlayerPawn->Controller);
		if (InventoryOwner.GetInterface())
		{
			InventoryOwner->RemoveInventoryItem(WeaponItem->GetItemGuid(), 1, false, false);
		}
	}
	__this->GrantedWeaponItem = nullptr;

	if (bGrantedWeaponWasCurrent)
	{
		PlayerPawn->EquipBestWeapon();
	}
}

DEFINE_FUNCTION(FortHeldObjectComponent::execDropHeldObject)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	DropHeldObject(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execDropObjectHeldInVehicle)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	DropObjectHeldInVehicle(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execGuideProjectileStopped)
{
	P_GET_STRUCT_REF(FHitResult, ImpactResult);
	P_FINISH;
	P_NATIVE_BEGIN;
	GuideProjectileStopped(Cast<UFortHeldObjectComponent>(Context), ImpactResult);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execHandleGuideProjectileDestroyed)
{
	P_GET_OBJECT(AActor, DestroyedActor);
	P_FINISH;
	P_NATIVE_BEGIN;
	HandleGuideProjectileDestroyed(Cast<UFortHeldObjectComponent>(Context), DestroyedActor);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execHandleOwnerAsBuildingActorDestroyed)
{
	P_GET_OBJECT(AActor, DamagedActor);
	P_GET_PROPERTY(FFloatProperty, Damage);
	P_GET_OBJECT(AController, InstigatedBy);
	P_GET_OBJECT(AActor, DamageCauser);
	P_GET_STRUCT(FVector, HitLocation);
	P_GET_OBJECT(UPrimitiveComponent, FHitComponent);
	P_GET_PROPERTY(FNameProperty, BoneName);
	P_GET_STRUCT(FVector, Momentum);
	P_FINISH;
	P_NATIVE_BEGIN;
	HandleOwnerAsBuildingActorDestroyed(Cast<UFortHeldObjectComponent>(Context), DamagedActor, Damage, InstigatedBy, DamageCauser, HitLocation, FHitComponent, BoneName, Momentum);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execHandleOwnerDestroyed)
{
	P_GET_OBJECT(AActor, DestroyedActor);
	P_FINISH;
	P_NATIVE_BEGIN;
	HandleOwnerDestroyed(Cast<UFortHeldObjectComponent>(Context), DestroyedActor);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execHoldObjectInVehicle)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	HoldObjectInVehicle(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execOnThrowComplete)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	OnThrowComplete(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execOnWeaponUnequipped)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	OnWeaponUnequipped(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execPickupHeldObject)
{
	P_GET_OBJECT(AFortPlayerPawn, PlayerPawn);
	P_FINISH;
	P_NATIVE_BEGIN;
	PickupHeldObject(Cast<UFortHeldObjectComponent>(Context), PlayerPawn);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execPlaceHeldObject)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	PlaceHeldObject(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execRemoveHeldObjectFromVehicle)
{
	P_FINISH;
	P_NATIVE_BEGIN;
	RemoveHeldObjectFromVehicle(Cast<UFortHeldObjectComponent>(Context));
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execThrowHeldObject)
{
	P_GET_STRUCT_REF(FVector, DetachLocation);
	P_GET_STRUCT_REF(FRotator, ThrowDirection);
	P_FINISH;
	P_NATIVE_BEGIN;
	ThrowHeldObject(Cast<UFortHeldObjectComponent>(Context), DetachLocation, ThrowDirection);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execThrownObjectEnteredWater)
{
	P_GET_OBJECT(AFortWaterBodyActor, WaterBody);
	P_GET_OBJECT(UFortWaterInteractionComponent, WaterInteractionComponent);
	P_GET_UBOOL(bIsFirstBody);
	P_FINISH;
	P_NATIVE_BEGIN;
	ThrownObjectEnteredWater(Cast<UFortHeldObjectComponent>(Context), WaterBody, WaterInteractionComponent, bIsFirstBody);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortHeldObjectComponent::execThrownObjectStopped)
{
	P_GET_STRUCT_REF(FHitResult, ImpactResult);
	P_FINISH;
	P_NATIVE_BEGIN;
	ThrownObjectStopped(Cast<UFortHeldObjectComponent>(Context), ImpactResult);
	P_NATIVE_END;
}

void FortHeldObjectComponent::LoadModule()
{
	UClass* HeldObjectClass = UFortHeldObjectComponent::StaticClass();
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"DropHeldObject", EFindName::FNAME_Add)), execDropHeldObject);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"DropObjectHeldInVehicle", EFindName::FNAME_Add)), execDropObjectHeldInVehicle);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"GuideProjectileStopped", EFindName::FNAME_Add)), execGuideProjectileStopped);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"HandleGuideProjectileDestroyed", EFindName::FNAME_Add)), execHandleGuideProjectileDestroyed);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"HandleOwnerAsBuildingActorDestroyed", EFindName::FNAME_Add)), execHandleOwnerAsBuildingActorDestroyed);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"HandleOwnerDestroyed", EFindName::FNAME_Add)), execHandleOwnerDestroyed);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"HoldObjectInVehicle", EFindName::FNAME_Add)), execHoldObjectInVehicle);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"OnThrowComplete", EFindName::FNAME_Add)), execOnThrowComplete);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"OnWeaponUnequipped", EFindName::FNAME_Add)), execOnWeaponUnequipped);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"PickupHeldObject", EFindName::FNAME_Add)), execPickupHeldObject);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"PlaceHeldObject", EFindName::FNAME_Add)), execPlaceHeldObject);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"RemoveHeldObjectFromVehicle", EFindName::FNAME_Add)), execRemoveHeldObjectFromVehicle);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"ThrowHeldObject", EFindName::FNAME_Add)), execThrowHeldObject);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"ThrownObjectEnteredWater", EFindName::FNAME_Add)), execThrownObjectEnteredWater);
	FMemoryLibrary::ExecHook(HeldObjectClass->FindFunctionByName(FName(L"ThrownObjectStopped", EFindName::FNAME_Add)), execThrownObjectStopped);
}
