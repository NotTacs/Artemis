#pragma once
#include "CoreMinimal.h"

class FortAthenaPatrolPathPointProvider
{
private:
	class Originals
	{
	public:
		static inline void (*InitPointProvider)(AFortAthenaPatrolPathPointProvider* __this, AFortAthenaPatrolPath* PatrolPath, bool bCopyFiltersTags);
		static inline void (*DisablePointProvider)(void* PointProviderInterface);
		static inline void (*PatrolPathBeginPlay)(AFortAthenaPatrolPath* __this);
	};
public:
	static void PatrolPathBeginPlay(AFortAthenaPatrolPath* __this);
	static void InitPointProvider(AFortAthenaPatrolPathPointProvider* __this, AFortAthenaPatrolPath* PatrolPath, bool bCopyFiltersTags);
	static void DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this);
	static bool GetValidLocation(IFortAthenaLivingWorldPointProviderInterface* __this, const FFortAthenaLivingWorldPointProviderFilterRules* FilterRules, FVector* OutPosition, FRotator* OutRotation);
	static void LoadModule();
};
