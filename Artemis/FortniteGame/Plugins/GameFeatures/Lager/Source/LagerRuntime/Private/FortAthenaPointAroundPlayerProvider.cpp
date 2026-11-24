#include "pch.h"
#include "../Public/FortAthenaPointAroundPlayerProvider.h"
#include "../Public/FortAthenaLivingWorldManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

bool FortAthenaPointAroundPlayerProvider::IsInSafeZoneAndAllowedDensity(AFortAthenaPointAroundPlayerProvider* __this, const FVector& Location, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules)
{
	FFortAthenaLivingWorldPointProviderFilterRules SafeZoneAndDensityRules = FilterRules;
	SafeZoneAndDensityRules.bCanSpawnWithoutMatchingPlayerDistance = true;
	return FortAthenaLivingWorldManager::IsPointWithinFilterRules(FortAthenaLivingWorldManager::GetCurrent(__this->GetWorld()), __this->CachedGameState, SafeZoneAndDensityRules, Location);
}

bool FortAthenaPointAroundPlayerProvider::IsPlayerValid(AFortAthenaPointAroundPlayerProvider* __this, AActor* Player, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules)
{
	if (!Player || !IsValid(Player))
	{
		return false;
	}

	if (!__this->IgnorePlayerWithTag.TagName.IsNone())
	{
		TScriptInterface<IGameplayTagAssetInterface> TagInterface;
		TagInterface.SetObject(Player);
		TagInterface.SetInterface(Cast<IGameplayTagAssetInterface>(Player));
		if (TagInterface.GetInterface() && UBlueprintGameplayTagLibrary::DoesTagAssetInterfaceHaveTag(TagInterface, __this->IgnorePlayerWithTag))
		{
			return false;
		}
	}

	const FVector PlayerLocation = Player->K2_GetActorLocation();

	return IsInSafeZoneAndAllowedDensity(__this, PlayerLocation, FilterRules);
}

AActor* FortAthenaPointAroundPlayerProvider::FindRandomPlayer(AFortAthenaPointAroundPlayerProvider* __this, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules)
{
	AFortGameModeAthena* GameMode = Cast<AFortGameModeAthena>(__this->GetWorld()->AuthorityGameMode);
	if (!GameMode)
	{
		return nullptr;
	}

	const int32 NumPlayers = GameMode->AlivePlayers.Num();
	const int32 NumBots = __this->bGenerateAroundPlayerBots ? GameMode->AliveBots.Num() : 0;
	const int32 NumCandidates = NumPlayers + NumBots;
	if (NumCandidates <= 0)
	{
		return nullptr;
	}

	const int32 StartIndex = UKismetMathLibrary::RandomInteger(NumCandidates);
	for (int32 Offset = 0; Offset < NumCandidates; ++Offset)
	{
		const int32 CandidateIndex = (StartIndex + Offset) % NumCandidates;

		AController* Controller = CandidateIndex < NumPlayers
			? static_cast<AController*>(GameMode->AlivePlayers[CandidateIndex])
			: static_cast<AController*>(GameMode->AliveBots[CandidateIndex - NumPlayers]);

		AActor* Player = Controller ? Controller->Pawn : nullptr;
		if (IsPlayerValid(__this, Player, FilterRules))
		{
			return Player;
		}
	}

	return nullptr;
}


AActor* FortAthenaPointAroundPlayerProvider::FindValidPlayer(AFortAthenaPointAroundPlayerProvider* __this, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules)
{
	return FindRandomPlayer(__this, FilterRules);
}

void FortAthenaPointAroundPlayerProvider::EnablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this)
{
	Originals::EnablePointProvider(__this);

	AFortAthenaPointAroundPlayerProvider* PointProvider = Cast< AFortAthenaPointAroundPlayerProvider>(__this->_getUObject());
	FortAthenaLivingWorldManager::RegisterPointProvider(FortAthenaLivingWorldManager::GetCurrent(PointProvider->GetWorld()), PointProvider);
}

void FortAthenaPointAroundPlayerProvider::DisablePointProvider(IFortAthenaLivingWorldPointProviderInterface* __this)
{
	Originals::DisablePointProvider(__this);

	AFortAthenaPointAroundPlayerProvider* PointProvider = Cast<AFortAthenaPointAroundPlayerProvider>(__this->_getUObject());
	FortAthenaLivingWorldManager::UnregisterPointProvider(FortAthenaLivingWorldManager::GetCurrent(PointProvider->GetWorld()), PointProvider);
}

bool FortAthenaPointAroundPlayerProvider::GetValidLocation(IFortAthenaLivingWorldPointProviderInterface* __this, const FFortAthenaLivingWorldPointProviderFilterRules& FilterRules, FVector& OutPosition, FRotator& OutRotation)
{
	AFortAthenaPointAroundPlayerProvider* PointProvider = Cast<AFortAthenaPointAroundPlayerProvider>(__this->_getUObject());

	if (!PointProvider->CachedGameState)
	{
		return false;
	}

	UWorld* World = PointProvider->GetWorld();
	AActor* Player = FindValidPlayer(PointProvider, FilterRules);
	if (!World || !Player)
	{
		return false;
	}

	if (!PointProvider->QueryTemplate)
	{
		OutPosition = Player->K2_GetActorLocation();
		OutRotation = Player->K2_GetActorRotation();
		return true;
	}

	FEnvQueryRequest QueryRequest(PointProvider->QueryTemplate, Player);
	TSharedPtr<FEnvQueryResult> QueryResult = UEnvQueryManager::GetCurrent(World)->RunInstantQuery(QueryRequest, PointProvider->RunMode);
	if (!QueryResult.IsValid() || !QueryResult->IsSuccessful())
	{
		return false;
	}

	TArray<FVector> Locations;
	QueryResult->GetAllAsLocations(Locations);
	for (const FVector& Location : Locations)
	{
		if (IsInSafeZoneAndAllowedDensity(PointProvider, Location, FilterRules))
		{
			OutPosition = Location;
			OutRotation = UKismetMathLibrary::FindLookAtRotation(Player->K2_GetActorLocation(), Location);
			return true;
		}
	}

	return false;
}

void FortAthenaPointAroundPlayerProvider::LoadModule()
{
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaPointAroundPlayerProvider::GetDefaultObj())->VTable, 0x2, GetValidLocation);
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaPointAroundPlayerProvider::GetDefaultObj())->VTable, 0xA, EnablePointProvider, Originals::EnablePointProvider);
	FMemoryLibrary::VFTHook(Cast<IFortAthenaLivingWorldPointProviderInterface>(AFortAthenaPointAroundPlayerProvider::GetDefaultObj())->VTable, 0xB, DisablePointProvider, Originals::DisablePointProvider);
}
