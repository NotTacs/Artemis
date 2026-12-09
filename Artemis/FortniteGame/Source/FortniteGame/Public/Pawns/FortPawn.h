#pragma once
#include "CoreMinimal.h"

class FortPawn
{
private:
	class Originals
	{
	public:
		static inline void (*PossessedBy)(AFortPawn* __this, AController* NewController);
		static inline void (*UnPossessed)(AFortPawn* __this);
	};
public:
	static void MovingEmoteStopped(AFortPawn* __this);
	static DEFINE_FUNCTION(execMovingEmoteStopped);
	static void PossessedBy(AFortPawn* __this, AController* NewController);
	static void UnPossessed(AFortPawn* __this);
	static void ServerHoistDBNOPlayer_Implementation(AFortPlayerPawn* __this, AFortPlayerPawn* InDBNOHoistee);
	static void LoadModule();
};