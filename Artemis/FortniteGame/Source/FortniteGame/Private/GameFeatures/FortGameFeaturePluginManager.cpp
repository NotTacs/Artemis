#include "pch.h"
#include "../../Public/GameFeatures/FortGameFeaturePluginManager.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortGameModeAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortGameFeature_PlaylistObserver::OnGameFeatureRegistering(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, const FString& PluginName, const FString& PluginURL)
{
	Originals::OnGameFeatureRegistering(__this, GameFeatureData, PluginName, PluginURL);
	for (const FWorldContext* WorldContext : UEngine::GetEngine()->GetWorldContexts())
	{
		UWorld* World = WorldContext->World();
		if (!World)
		{
			continue;
		}

		
		if (AFortGameModeAthena* FortGameMode = Cast<AFortGameModeAthena>(World->AuthorityGameMode))
		{
			FortGameModeAthena::AddGameFeature(FortGameMode, Cast<UFortGameFeatureData>(GameFeatureData));
		}
	}
}

void FortGameFeature_PlaylistObserver::OnGameFeatureDeactivating(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, FGameFeatureDeactivatingContext& Context, const FString& PluginURL)
{
	Originals::OnGameFeatureDeactivating(__this, GameFeatureData, Context, PluginURL);
	for (const FWorldContext* WorldContext : UEngine::GetEngine()->GetWorldContexts())
	{
		UWorld* World = WorldContext->World();
		if (!World)
		{
			continue;
		}


		if (AFortGameModeAthena* FortGameMode = Cast<AFortGameModeAthena>(World->AuthorityGameMode))
		{
			FortGameModeAthena::RemoveGameFeature(FortGameMode, Cast<UFortGameFeatureData>(GameFeatureData));
		}
	}
}

void FortGameFeature_PlaylistObserver::LoadModule()
{
	FMemoryLibrary::DetourHook(0x1C4DC68, OnGameFeatureRegistering, Originals::OnGameFeatureRegistering);
	FMemoryLibrary::DetourHook(0x1200A18, OnGameFeatureDeactivating, Originals::OnGameFeatureDeactivating);
}