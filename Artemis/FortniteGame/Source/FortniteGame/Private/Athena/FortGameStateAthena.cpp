#include "pch.h"
#include "../../Public/Athena/FortGameStateAthena.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\Systems\AthenaAIServicePlayerBots.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortGameStateAthena::PlacePlayersInAircraft(AFortGameStateAthena* __this)
{
	Originals::PlacePlayersInAircraft(__this);
	AthenaAIServicePlayerBots::PlacePlayerBotsInAircraft(UAthenaAIBlueprintLibrary::GetAIServicePlayerBots(UWorld::GetWorld()), __this->Aircrafts);
}

bool FortGameStateAthena::CanUpdateGamePhaseStep(AFortGameStateAthena* __this)
{
	return true; /*because IsDedicatedInstance does not return true until later on our gs (due to late inject) the gameinstance creates the loadingscreenmanager which shouldn't exist*/
}

void FortGameStateAthena::OnPlaylistDataLoadCompleted(AFortGameStateAthena* __this)
{
	UFortPlaylistAthena* CurrentPlaylistData = __this->CurrentPlaylistInfo.OverridePlaylist ? __this->CurrentPlaylistInfo.OverridePlaylist : __this->CurrentPlaylistInfo.BasePlaylist;
	if (CurrentPlaylistData)
	{
		const FGameplayTagContainer PlaylistContextTags = __this->GetAthenaPlaylistContextTags();
		for (auto It = UGameFeaturesSubsystem::Get().GameFeaturePluginStateMachines.CreateConstIterator(); It; ++It)
		{
			const UGameFeaturePluginStateMachine* StateMachine = It.Value();
			const UGameFeatureData* GameFeatureData = StateMachine ? StateMachine->StateProperties.GameFeatureData : nullptr;
			if (!GameFeatureData)
			{
				continue;
			}

			for (const UGameFeatureAction* Action : GameFeatureData->Actions)
			{
				const UFortGameFeatureAction_AddToPlaylists* AddToPlaylists = Cast<UFortGameFeatureAction_AddToPlaylists>(Action);
				if (AddToPlaylists && AddToPlaylists->PlaylistQuery.Matches(PlaylistContextTags))
				{
					const FString PluginName = UKismetStringLibrary::Conv_NameToString(AddToPlaylists->PluginName);
					if (!CurrentPlaylistData->BuiltInGameFeaturePluginsToLoad.Contains(PluginName))
					{
						CurrentPlaylistData->BuiltInGameFeaturePluginsToLoad.Add(PluginName);
					}
				}
			}
		}
	}

	Originals::OnPlaylistDataLoadCompleted(__this);
}

void FortGameStateAthena::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5fc03ec, PlacePlayersInAircraft, Originals::PlacePlayersInAircraft);
	FMemoryLibrary::DetourHook(0x1026d28, CanUpdateGamePhaseStep);
	FMemoryLibrary::DetourHook(0x13b7764, OnPlaylistDataLoadCompleted, Originals::OnPlaylistDataLoadCompleted);
}