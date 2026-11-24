#pragma once
#include "CoreMinimal.h"

class FortAthenaPointAroundPlayerProvider
{
private:
	class Originals
	{
	public:
		static inline void (*EnablePointProvider)(void* PointProviderInterface);
		static inline void (*DisablePointProvider)(void* PointProviderInterface);
	};

	static bool IsInSafeZoneAndAllowedDensity(AFortAthenaPointAroundPlayerProvider* __this, const FVector& Location, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules);
	static bool IsPlayerValid(AFortAthenaPointAroundPlayerProvider* __this, AActor* Player, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules);
	static AActor* FindRandomPlayer(AFortAthenaPointAroundPlayerProvider* __this, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules);
	static AActor* FindValidPlayer(AFortAthenaPointAroundPlayerProvider* __this, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules);
public:
	static void EnablePointProvider(IFortAthenaLivingWorldPointProviderInterface* PointProviderInterface);
	static void DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* PointProviderInterface);
	static bool GetValidLocation(IFortAthenaLivingWorldPointProviderInterface* PointProviderInterface, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules, FVector& OutPosition, FRotator& OutRotation);
	static void LoadModule();
};
