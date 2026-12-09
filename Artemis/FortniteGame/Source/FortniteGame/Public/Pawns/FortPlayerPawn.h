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
	static void LoadModule();
};