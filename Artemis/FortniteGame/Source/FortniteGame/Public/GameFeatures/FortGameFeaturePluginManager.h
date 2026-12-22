#pragma once
#include "CoreMinimal.h"

class FortGameFeature_PlaylistObserver
{
private:
	class Originals
	{
	public:
		static inline void (*OnGameFeatureRegistering)(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, const FString& PluginName, const FString& PluginURL);
		static inline void (*OnGameFeatureDeactivating)(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, FGameFeatureDeactivatingContext& Context, const FString& PluginURL);
	};
public:
	static void OnGameFeatureRegistering(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, const FString& PluginName, const FString& PluginURL);
	static void OnGameFeatureDeactivating(UFortGameFeature_PlaylistObserver* __this, const UGameFeatureData* GameFeatureData, FGameFeatureDeactivatingContext& Context, const FString& PluginURL);
	static void LoadModule();
};