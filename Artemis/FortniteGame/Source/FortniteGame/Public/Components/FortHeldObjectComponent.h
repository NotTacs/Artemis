#pragma once
#include "CoreMinimal.h"

class FortHeldObjectComponent
{
public:
	static void ApplyHeldObjectTags(UFortHeldObjectComponent* __this);
	static void RemoveHeldObjectTags(UFortHeldObjectComponent* __this);
	static void SetupOwningPawn(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn);
	static void ClearOwningPawn(UFortHeldObjectComponent* __this);
	static void AttachToOwningPawn(UFortHeldObjectComponent* __this);
	static void DetachFromOwningPawn(UFortHeldObjectComponent* __this);
	static void ValidateDetachLocation(UFortHeldObjectComponent* __this, FVector& InOutDetachLocation);
	static void ApplyMovementHeldObjectData(UFortHeldObjectComponent* __this);

	static void DropHeldObject(UFortHeldObjectComponent* __this);
	static void DropObjectHeldInVehicle(UFortHeldObjectComponent* __this);
	static bool EquipBackingWeapon(UFortHeldObjectComponent* __this);
	static void GuideProjectileStopped(UFortHeldObjectComponent* __this, const FHitResult& ImpactResult);
	static void HandleGuideProjectileDestroyed(UFortHeldObjectComponent* __this, AActor* DestroyedActor);
	static void HandleOwnerAsBuildingActorDestroyed(UFortHeldObjectComponent* __this, AActor* DamagedActor, float Damage, AController* InstigatedBy, AActor* DamageCauser, FVector HitLocation, UPrimitiveComponent* FHitComponent, FName BoneName, FVector Momentum);
	static void HandleOwnerDestroyed(UFortHeldObjectComponent* __this, AActor* DestroyedActor);
	static void HoldObjectInVehicle(UFortHeldObjectComponent* __this);
	static void OnThrowComplete(UFortHeldObjectComponent* __this);
	static void OnWeaponUnequipped(UFortHeldObjectComponent* __this);
	static void PickupHeldObject(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn);
	static void PlaceHeldObject(UFortHeldObjectComponent* __this);
	static void RemoveHeldObjectFromVehicle(UFortHeldObjectComponent* __this);
	static void ThrowHeldObject(UFortHeldObjectComponent* __this, const FVector& DetachLocation, const FRotator& ThrowDirection);
	static void ThrownObjectEnteredWater(UFortHeldObjectComponent* __this, AFortWaterBodyActor* WaterBody, UFortWaterInteractionComponent* WaterInteractionComponent, bool bIsFirstBody);
	static void ThrownObjectStopped(UFortHeldObjectComponent* __this, const FHitResult& ImpactResult);
	static void UnequipBackingWeapon(UFortHeldObjectComponent* __this, AFortPlayerPawn* PlayerPawn);

	static DEFINE_FUNCTION(execDropHeldObject);
	static DEFINE_FUNCTION(execDropObjectHeldInVehicle);
	static DEFINE_FUNCTION(execGuideProjectileStopped);
	static DEFINE_FUNCTION(execHandleGuideProjectileDestroyed);
	static DEFINE_FUNCTION(execHandleOwnerAsBuildingActorDestroyed);
	static DEFINE_FUNCTION(execHandleOwnerDestroyed);
	static DEFINE_FUNCTION(execHoldObjectInVehicle);
	static DEFINE_FUNCTION(execOnThrowComplete);
	static DEFINE_FUNCTION(execOnWeaponUnequipped);
	static DEFINE_FUNCTION(execPickupHeldObject);
	static DEFINE_FUNCTION(execPlaceHeldObject);
	static DEFINE_FUNCTION(execRemoveHeldObjectFromVehicle);
	static DEFINE_FUNCTION(execThrowHeldObject);
	static DEFINE_FUNCTION(execThrownObjectEnteredWater);
	static DEFINE_FUNCTION(execThrownObjectStopped);
	static void LoadModule();
};
