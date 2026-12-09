#pragma once
#include "CoreMinimal.h"

class FortAIController
{
private:
	class Originals
	{
	public:
		static inline void (*OnDamaged)(AFortAIController* __this, AFortPawn* InstigatingPawn);
	};
public:
	static void OnDamaged(AFortAIController* __this, AFortPawn* InstigatingPawn);
	static void LoadModule();
};