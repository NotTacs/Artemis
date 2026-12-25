#include "CoreMinimal.h"

class FortAthenaVehicleSpawner
{
	class Originals
	{
	public:
		static inline void (*BeginPlay)(AFortAthenaVehicleSpawner* __this);
	};
public:
	static bool ShouldSelfSpawnVehicle(AFortAthenaVehicleSpawner* __this);
	static void BeginPlay(AFortAthenaVehicleSpawner* __this);
	static void CheckForSelfSpawn(AFortAthenaVehicleSpawner* __this);
	static void LoadModule();
};