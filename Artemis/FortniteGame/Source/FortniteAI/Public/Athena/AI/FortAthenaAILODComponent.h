#pragma once
#include "CoreMinimal.h"

class FortAthenaAILODComponent
{
private:
	class Originals
	{
	public:
		static inline void (*BeginPlay)(UFortAthenaAILODComponent* __this);
		static inline void (*EndPlay)(UFortAthenaAILODComponent* __this, EEndPlayReason EndPlayReason);
	};
public:
	static void BeginPlay(UFortAthenaAILODComponent* __this);
	static void EndPlay(UFortAthenaAILODComponent* __this, EEndPlayReason EndPlayReason);
	static void LoadModule();
};