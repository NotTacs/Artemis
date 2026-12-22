#pragma once
#include "CoreMinimal.h"

class FortPlayerPawn
{
private:
	class Originals
	{
	public:
		static inline void (*PossessedBy)(AFortPlayerPawn* __this, AController* NewController);
	};
public:
	static void PossessedBy(AFortPlayerPawn* __this, AController* NewController);
	static void ServerHoistDBNOPlayer_Implementation(AFortPlayerPawn* __this, AFortPlayerPawn* InDBNOHoistee);
	static void SetHeldObject(AFortPlayerPawn* __this, AActor* InHeldObject);
	static void ServerHandlePickupInfo_Implementation(AFortPlayerPawn* __this, AFortPickup* Pickup, FFortPickupRequestInfo Params);
	static void OnCapsuleBeginOverlap(AFortPlayerPawn* __this, AActor* OtherActor);
	DECLARE_FUNCTION(execOnCapsuleBeginOverlap);
	static void UpdateCosmeticLoadout(AFortPlayerPawn* __this);
	static void LoadModule();
};