#include "CoreMinimal.h"

class FortAthenaAISpawnerDataComponent_CosmeticLoadout
{
	class Originals
	{
	public:
		static inline void (*OnSpawned)(UFortAthenaAISpawnerDataComponent_CosmeticLoadout* __this, APawn* PawnAI);
	};

public:
	static void OnSpawned(UFortAthenaAISpawnerDataComponent_CosmeticLoadout* __this, APawn* PawnAI);
	static void GetLoadout_Implementation(UFortAthenaAISpawnerDataComponent_CosmeticLoadout* __this, FFortAthenaLoadout& OutLoadout);
	static void LoadModule();
};