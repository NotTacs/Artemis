#pragma once
#include "CoreMinimal.h"

class FortGameStateAthena
{
private:
	class Originals
	{
	public:
		static inline void (*PlacePlayersInAircraft)(AFortGameStateAthena* __this);
		static inline void (*OnPlaylistDataLoadCompleted)(AFortGameStateAthena* __this);
	};
public:
	static void PlacePlayersInAircraft(AFortGameStateAthena* __this);
	static bool CanUpdateGamePhaseStep(AFortGameStateAthena* __this);
	static void OnPlaylistDataLoadCompleted(AFortGameStateAthena* __this);
	static void LoadModule();
};