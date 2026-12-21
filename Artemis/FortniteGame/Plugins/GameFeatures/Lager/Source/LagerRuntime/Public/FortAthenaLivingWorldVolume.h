#pragma once
#include "CoreMinimal.h"

class FortAthenaLivingWorldPointProviderInterface
{
public:
	static void EnablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this);
	static void DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this);
	static void LoadModule();
};

class FortAthenaLivingWorldVolume
{
private:
	class Originals
	{
	public:
		static inline void (*BeginPlay)(AFortAthenaLivingWorldVolume* __this);
		static inline void (*EndPlay)(AFortAthenaLivingWorldVolume* __this, int32 EndPlayReason);
	};

	struct FVolumePlacement
	{
		const char* VolumeName;
		const char* PoiTag;
		float HalfExtent;
		float OffsetX;
		float OffsetY;
	};

	static inline const FVolumePlacement VolumePlacements[] = /*PLEASE DONT BULLY ME FOR THIS CODE ITS ALL AI IK BUT THERE WAS NO OTHER WAY*/
	{
		{ "FortAthenaLivingWorldVolume_Terrestrial_Labrador_LootLlama", nullptr, 125000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_AllRivers", nullptr, 125000.0f },
		{ "LivingWorldVolume_WeatherVolume", nullptr, 125000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Desert_Desert", "Athena.Location.UnNamedPOI.BuriedDesertTown", 25000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Desert_NorthSevenMachine", "Athena.Location.UnNamedPOI.Seven.FB.04", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Desert_WestSevenMachine", "Athena.Location.UnNamedPOI.DesertOasis", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Farm_East_0", "Athena.Location.UnNamedPOI.LlamaFarm", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Farm_East_1", "Athena.Location.UnnamedPOI.CrackshotsCabin", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_Camp", "Athena.Location.POI.CampCuddles", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_CampJonesy", "Athena.Location.POI.TheJoneses", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_Center", "Athena.Location.UnNamedPOI.RangerTower", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_Daily", "Athena.Location.POI.DailyBugle", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_LumberMill", "Athena.Location.POI.LogJam", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_Mine", "Athena.Location.POI.ShiftyShafts", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Forest_Mine_2", "Athena.Location.UnNamedPOI.SmallMine", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesySouth", "Athena.Location.UnNamedPOI.RuinedTempleJungle", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest", "Athena.Location.UnNamedPOI.HiddenVillage", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_0", "Athena.Location.POI.TheJoneses", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_1", "Athena.Location.POI.Sanctuary", 10000.0f, 0.0f, 12000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_2", "Athena.Location.POI.CreamyCrossroads", 10000.0f, -11000.0f, 6000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_3", "Athena.Location.POI.DailyBugle", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_4", "Athena.Location.POI.SleepySound", 10000.0f, 0.0f, 12000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_5", "Athena.Location.UnNamedPOI.BoatRentals", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_6", "Athena.Location.UnNamedPOI.Seven.FB.06", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_7", "Athena.Location.POI.TiltedTowers", 10000.0f, -12000.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_8", "Athena.Location.POI.TiltedTowers", 10000.0f, -8500.0f, -8500.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_12", "Athena.Location.POI.CampCuddles", 10000.0f, 8500.0f, 8500.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_13", "Athena.Location.POI.CampCuddles", 10000.0f, 8500.0f, -8500.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampJonesyWest_14", "Athena.Location.POI.DailyBugle", 10000.0f, 10000.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_CampSouth", "Athena.Location.UnNamedPOI.VanLife", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_DailyEast", "Athena.Location.UnNamedPOI.SunnyStepRuin", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_DailyEast_0", "Athena.Location.UnNamedPOI.BlockHouse", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_DailyEast_1", "Athena.Location.POI.DailyBugle", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_GreasyGroveEast", "Athena.Location.POI.GreasyGrove", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_GreasyGroveEast_1", "Athena.Location.UnNamedPOI.RadioTower", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_IOEast", "Athena.Location.UnNamedPOI.Seven.FB.06", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_IONorth", "Athena.Location.UnNamedPOI.Seven.FB.03", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_Suburbia", "Athena.Location.POI.CreamyCrossroads", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Terrestrial_Planes_SuburbiaSouth", "Athena.Location.UnNamedPOI.DirtTrack", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Water_BeachRentals", "Athena.Location.UnNamedPOI.BeachShacks", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_BeachyBluffs", "Athena.Location.UnNamedPOI.CliffHouse", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_Camp", "Athena.Location.UnNamedPOI.LootLake", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Water_CampCod_Cove", "Athena.Location.UnNamedPOI.BoatClub", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_CampCod_Cove_1", "Athena.Location.UnNamedPOI.LoopersLanding", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_Carl_6", "Athena.Location.UnNamedPOI.PirateRowBoat", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_CliffsideRuinedHouses", "Athena.Location.UnNamedPOI.FancyMansion", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_CoralCove_12", "Athena.Location.UnNamedPOI.RustyCarBeach", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_CrashedCargo_13", "Athena.Location.UnNamedPOI.WreckRavine", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_DirtyDocks", "Athena.Location.UnNamedPOI.LoggingDock", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_Fortilla", "Athena.Location.UnNamedPOI.Adrift", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_Foundation", "Athena.Location.UnNamedPOI.FishyIsland", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_GrottoRuins", "Athena.Location.UnNamedPOI.RuinedTempleTropical", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_GrottoRuins_6", "Athena.Location.UnNamedPOI.BeachCarPark", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_HilltopHouse", "Athena.Location.UnNamedPOI.DesertMansion", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_HomelyHills", "Athena.Location.UnNamedPOI.BirdingDunes", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_Lighthouse", "Athena.Location.UnnamedPOI.Lighthouse", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_LumberMill", "Athena.Location.UnNamedPOI.LootLakeIsland", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Water_LumberMill_9", "Athena.Location.POI.LogJam", 10000.0f, 8500.0f, -8500.0f },
		{ "FortAthenaLivingWorldVolume_Water_LumberMill_10", "Athena.Location.POI.LogJam", 10000.0f, -8500.0f, 8500.0f },
		{ "FortAthenaLivingWorldVolume_Water_LumberMill_11", "Athena.Location.POI.LogJam", 10000.0f, 0.0f, 0.0f },
		{ "FortAthenaLivingWorldVolume_Water_PipePerson", "Athena.Location.UnNamedPOI.FishingShacks", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PipePerson_0", "Athena.Location.UnNamedPOI.WindmillFarm", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PipePerson_14", "Athena.Location.UnNamedPOI.Seven.FB.05", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PipePerson_3", "Athena.Location.UnNamedPOI.Seven.FB.02", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PowerPlant", "Athena.Location.UnNamedPOI.PowerTower", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PowerPlant_9", "Athena.Location.UnNamedPOI.SunnyStepRuin", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_PowerPlant_10", "Athena.Location.UnNamedPOI.TinyTimberTent", 15000.0f },
		{ "FortAthenaLivingWorldVolume_Water_ShadowAgency", "Athena.Location.UnNamedPOI.BoatRentals", 10000.0f },
		{ "FortAthenaLivingWorldVolume_Water_SirenIsland", "Athena.Location.UnNamedPOI.Seven.FB.03", 15000.0f },
	};

	static void RecreateBrushComponent(AFortAthenaLivingWorldVolume* __this);
	static void RunEQS(AFortAthenaLivingWorldVolume* __this);
	static void RefreshEQSConfig(AFortAthenaLivingWorldVolume* __this);
	static void StartEQS(AFortAthenaLivingWorldVolume* __this);
	static void OnEnvQueryFinished(AFortAthenaLivingWorldVolume* __this, const TSharedPtr<FEnvQueryResult>& Result);
	static void OnWorldFinishedInitialization(AFortAthenaLivingWorldVolume* __this, const FGameplayTagContainer& ContextTags);
public:
	static void EnablePointProvider(AFortAthenaLivingWorldVolume* __this);
	static void DisablePointProvider(AFortAthenaLivingWorldVolume* __this);
	static void BeginPlay(AFortAthenaLivingWorldVolume* __this);
	static void EndPlay(AFortAthenaLivingWorldVolume* __this, int32 EndPlayReason);
	static void LoadModule();
};
