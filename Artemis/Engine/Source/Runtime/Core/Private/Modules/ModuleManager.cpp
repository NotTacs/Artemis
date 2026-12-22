#include "pch.h"
#include "../../Public/Modules/ModuleManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Source/Runtime/Engine/Classes/Engine/Engine.h"
#include "Engine/Source/Runtime/Engine/Classes/Engine/World.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortGameModeAthena.h"
#include "Engine\Source\Runtime\Engine\Classes\Engine\NetDriver.h"
#include "Engine\Source\Runtime\EngineSettings\Public\EngineSettingsModule.h"
#include "FortniteGame\Source\FortniteGame\Public\FortGameInstance.h"
#include "Engine\Plugins\Online\OnlineSubsystemUtils\Source\OnlineSubsystemUtils\Public\OnlineBeaconClient.h"
#include "Engine\Restricted\NotForLicensees\Plugins\OnlineGameplayFramework\Source\McpProfileSys\Public\McpProfileGroup.h"
#include "Engine\Source\Runtime\Core\Public\Misc\CommandLine.h"
#include "FortniteGame\Source\FortniteGame\Public\FortGameSessionDedicated.h"
#include "FortniteGame\Source\FortniteGame\Public\Lobby\FortGameModeEmptyDedicated.h"
#include "Engine\Source\Runtime\Core\Public\CoreGlobals.h"
#include "FortniteGame\Source\FortniteGame\Public\Online\FortGameSessionDedicatedAthena.h"
#include "Engine\Plugins\Runtime\GameplayAbilities\Source\GameplayAbilities\Public\AbilitySystemComponent.h"
#include "FortniteGame\Source\FortniteGame\Public\Components\FortControllerComponent_Aircraft.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPlayerControllerAthena.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\Systems\AthenaAIServicePlayerBots.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\Navigation\AthenaNavSystem.h"
#include "Engine\Source\Runtime\CoreUObject\Public\UObject\Object.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPoiVolume.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\ControllerComponents\FortControllerComponent_MapDiscoverability.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortGameStateAthena.h"
#include "FortniteGame\Source\FortniteGame\Public\Player\FortPlayerController.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortInventoryOwnerInterface.h"
#include "FortniteGame\Source\FortniteGame\Public\FortKismetLibrary.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPlayerPawnAthena.h"
#include "FortniteGame\Source\FortniteGame\Public\Pawns\FortPawn.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortAthenaCreativePortal.h"
#include "FortniteGame\Plugins\GameFeatures\Lager\Source\LagerRuntime\Public\FortAthenaLivingWorldManager.h"
#include "FortniteGame\Plugins\GameFeatures\Lager\Source\LagerRuntime\Public\FortAthenaLivingWorldVolume.h"
#include "FortniteGame\Plugins\GameFeatures\Lager\Source\LagerRuntime\Public\FortAthenaPatrolPathPointProvider.h"
#include "FortniteGame\Plugins\GameFeatures\Lager\Source\LagerRuntime\Public\FortAthenaPointAroundPlayerProvider.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryGenerator_PointsOnBuildingActors.h"
#include "FortniteGame\Source\FortniteGame\Public\FortLevelSaveComponent.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortCreativePortalManager.h"
#include "FortniteGame\Source\FortniteGame\Public\FortVolumeActiveUsers.h"
#include "FortniteGame\Source\FortniteGame\Public\Player\FortPlayerControllerGameplay.h"
#include "FortniteGame\Source\FortniteGame\Public\Abilities\Tasks\FortAbilityTask_PlayMontageWaitTarget.h"
#include "FortniteGame\Source\FortniteGame\Public\FortGameModeZone.h"
#include "FortniteGame\Source\FortniteGame\Public\Pawns\FortAIPawn.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAILODComponent.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\Goals\AIGoalComponent.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIController.h"
#include "FortniteGame\Source\FortniteGame\Public\Pawns\FortPlayerPawn.h"
#include "FortniteGame\Source\FortniteGame\Public\Components\FortHeldObjectComponent.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\Perception\AthenaAISense_Hearing.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryGenerator_Enemies.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryGenerator_SpecificAssignmentGoals.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryTest_GoalFrustrationDiscouragement.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryGenerator_LootGoalsAthena.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortEQS\FortQueryGenerator_GoalOnCircle.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"
#include "FortniteGame\Source\FortniteGame\Public\Building\BuildingContainer.h"
#include "FortniteGame\Source\FortniteGame\Public\GameFeatures\FortGameFeaturePluginManager.h"
#include "Engine\Source\Runtime\NavigationSystem\Public\NavMesh\RecastNavMesh.h"
#include "Engine\Source\Runtime\NavigationSystem\Public\NavMesh\RecastNavMeshGenerator.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortAthenaSupplyDrop.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortPickup.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortWorldItem.h"
#include "FortniteGame\Source\FortniteGame\Public\Weapons\Data\FortWeaponItemDefinition.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAISpawnerDataComponent_CosmeticLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAISpawnerDataComponent_AIBotSkillset.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaBTTask_Interact.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAthenaAIBotController.h"

void FModuleManager::LoadAllModules()
{
	UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), L"log LogMatchmakingServiceDedicatedServer all", nullptr);
	UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), L"log LogAthenaBots VeryVerbose | log LogFortQuest VeryVerbose", nullptr);
	UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), L"log LogFortLevelSaveComponent VeryVerbose | log LogLevelSaveRecord VeryVerbose", nullptr);
	GameMapsSettings::LoadModule();
	World::LoadModule();
	RecastNavMesh::LoadModule();
	RecastNavMeshGenerator::LoadModule();
	FortGameModeAthena::LoadModule();
	NetDriver::LoadModule();
	CoreGlobals::LoadModule();
	FMemoryLibrary::SetTrue(0x78857F4); //AGameSession::KickPlayer
	//FMemoryLibrary::SetNull(0x258D0DC); //AFortGameState::StoreSessionId
	OnlineBeaconClient::LoadModule();
	McpProfileGroup::LoadModule();
	FCommandLine::LoadModule();
	FortGameSessionDedicated::LoadModule();
	FortGameModeEmptyDedicated::LoadModule();
	FMemoryLibrary::SetTrue(0xce8648); //FOnlineSubSystemImpl::IsDedicated
	FMemoryLibrary::SetNull(0x64540A0); //FortGameSessionDedicatedAthena::OnVerifyAuthComplete SCUFFED
	Object::LoadModule();
	FortGameSessionDedicatedAthena::LoadModule();
	AthenaAIServicePlayerBots::LoadModule();
	AthenaNavSystemConfig::LoadModule();
	FortPlayerControllerAthena::LoadModule();
	AbilitySystemComponent::LoadModule();
	FortControllerComponent_Aircraft::LoadModule();
	FortPoiVolume::LoadModule();
	FortControllerComponent_MapDiscoverability::LoadModule();
	FortGameStateAthena::LoadModule();
	FortPlayerController::LoadModule();
	FortInventoryOwnerInterface::LoadModule();
	FortKismetLibrary::LoadModule();
	FortPlayerPawnAthena::LoadModule();
	FortPawn::LoadModule();
	FortAthenaCreativePortal::LoadModule();
	FortAthenaLivingWorldManager::LoadModule();
	FortAthenaLivingWorldVolume::LoadModule();
	FortAthenaLivingWorldPointProviderInterface::LoadModule();
	FortAthenaPatrolPathPointProvider::LoadModule();
	FortAthenaPointAroundPlayerProvider::LoadModule();
	FortQueryGenerator_PointsOnBuildingActors::LoadModule();
	FortLevelSaveComponent::LoadModule();
	FortCreativePortalManager::LoadModule();
	FortVolumeActiveUsers::LoadModule();
	FortPlayerControllerGameplay::LoadModule();
	FortAbilityTask_PlayMontageWaitTarget::LoadModule();
	FortGameModeZone::LoadModule();
	FortAIPawn::LoadModule();
	FortAthenaAILODComponent::LoadModule();
	AIGoalComponent::LoadModule();
	FortAIController::LoadModule();
	FortPlayerPawn::LoadModule();
	FortHeldObjectComponent::LoadModule();
	AthenaAISense_Hearing::LoadModule();
	FortQueryGenerator_Enemies::LoadModule();
	FortQueryGenerator_SpecificAssignmentGoals::LoadModule();
	FortQueryTest_GoalFrustrationDiscouragement::LoadModule();
	FortQueryGenerator_LootGoalsAthena::LoadModule();
	FortQueryGenerator_GoalOnCircle::LoadModule();
	FortAIGoalManager::LoadModule();
	BuildingContainer::LoadModule();
	FortAthenaSupplyDrop::LoadModule();
	FortGameFeature_PlaylistObserver::LoadModule();
	FortAthenaAISpawnerDataComponent_CosmeticLibrary::LoadModule();
	FortAthenaAISpawnerDataComponent_AIBotSkillset::LoadModule();
	FortAthenaBTTask_Interact::LoadModule();
	FortAthenaAIBotController::LoadModule();
	FortPickup::LoadModule();
	FortWorldItem::LoadModule();
	FortWeaponItemDefinition::LoadModule();
	UE_LOG(LogModuleManager, Verbose, TEXT("All modules loaded"));
}