#include "pch.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "Engine/Source/Runtime/Engine/Classes/Engine/World.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortGameModeAthena.h"
#include "Engine\Source\Runtime\Engine\Classes\Engine\NetDriver.h"
#include "Engine\Source\Runtime\Core\Public\CoreGlobals.h"
#include "Engine\Plugins\Runtime\GameplayAbilities\Source\GameplayAbilities\Public\AbilitySystemComponent.h"
#include "FortniteGame\Source\FortniteGame\Public\Components\FortControllerComponent_Aircraft.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPlayerControllerAthena.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPlayerPawnAthena.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\Systems\AthenaAIServicePlayerBots.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\Navigation\AthenaNavSystem.h"
#include "Engine\Source\Runtime\CoreUObject\Public\UObject\Object.h"
#include "Backend/Public/Backend.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortPoiVolume.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\ControllerComponents\FortControllerComponent_MapDiscoverability.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortGameStateAthena.h"
#include "Engine\Restricted\NotForLicensees\Plugins\OnlineGameplayFramework\Source\McpProfileSys\Public\McpProfileGroup.h"
#include "FortniteGame\Source\FortniteGame\Public\Player\FortPlayerController.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortInventoryOwnerInterface.h"
#include "FortniteGame\Source\FortniteGame\Public\FortKismetLibrary.h"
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
#include "Engine\Source\Runtime\NavigationSystem\Public\NavMesh\RecastNavMesh.h"
#include "Engine\Source\Runtime\NavigationSystem\Public\NavMesh\RecastNavMeshGenerator.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortAthenaSupplyDrop.h"
#include "FortniteGame\Source\FortniteGame\Public\GameFeatures\FortGameFeaturePluginManager.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortPickup.h"
#include "FortniteGame\Source\FortniteGame\Public\Items\FortWorldItem.h"
#include "FortniteGame\Source\FortniteGame\Public\Weapons\Data\FortWeaponItemDefinition.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAISpawnerDataComponent_CosmeticLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaAISpawnerDataComponent_AIBotSkillset.h"
#include "FortniteGame\Source\FortniteAI\Public\Athena\AI\FortAthenaBTTask_Interact.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAthenaAIBotController.h"
#include "FortniteGame\Source\FortniteGame\Public\Athena\FortAthenaVehicleSpawner.h"
#include "FortniteGame\Source\FortniteGame\Public\FortVehicleManager.h"
#include "FortniteGame\Plugins\GameFeatures\Valet\Source\ValetRuntime\Public\FortDagwoodVehicleManager.h"

DWORD WINAPI Main(LPVOID lpThread)
{
    AllocConsole();
    FILE* File = nullptr;
    freopen_s(&File, "CONOUT$", "w+", stdout);
    MH_Initialize();
    Sleep(5000);
    Backend::LoadModule();
    World::LoadModule();
    RecastNavMesh::LoadModule();
    RecastNavMeshGenerator::LoadModule();
    CoreGlobals::LoadModule();
    FortGameModeAthena::LoadModule();
    NetDriver::LoadModule();
    AbilitySystemComponent::LoadModule();
    FortControllerComponent_Aircraft::LoadModule();
    FortPlayerControllerAthena::LoadModule();
    FortPlayerPawnAthena::LoadModule();
    FMemoryLibrary::SetTrue(0x78857F4); //AGameSession::KickPlayer
    FMemoryLibrary::SetNull(0x258D0DC); //AFortGameState::StoreGameSessionID undo this later
    FMemoryLibrary::SetTrue(0x17dd630); //UGameInstance::IsDedicatedServerInstance
    AthenaAIServicePlayerBots::LoadModule();
    Object::LoadModule();
    AthenaNavSystemConfig::LoadModule();
    FortPoiVolume::LoadModule();
    FortControllerComponent_MapDiscoverability::LoadModule();
    FortGameStateAthena::LoadModule();
    McpProfileGroup::LoadModule();
    FortPlayerController::LoadModule();
    FortInventoryOwnerInterface::LoadModule();
    FortKismetLibrary::LoadModule();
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
    FortAthenaVehicleSpawner::LoadModule();
    FortVehicleManager::LoadModule();
    FortDagwoodVehicleManager::LoadModule();
    UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), L"log LogFortQuest Verbose | log LogFortLevelSaveComponent VeryVerbose | log LogLevelSaveRecord VeryVerbose", nullptr);
    UKismetSystemLibrary::ExecuteConsoleCommand(UWorld::GetWorld(), L"log LogFortUIDirector", nullptr);
    UWorld::GetWorld()->OwningGameInstance->LocalPlayers[0]->PlayerController->SwitchLevel(CREATIVE ? L"Creative_NoApollo_Terrain" : L"Artemis_Terrain");
    UWorld::GetWorld()->OwningGameInstance->LocalPlayers.Remove(0);
    return 0;
}

BOOL APIENTRY DllMain( HMODULE hModule, DWORD reason, LPVOID lpReserved)
{
    if (reason == 1)
    {
        CreateThread(0, 0, Main, 0, 0, 0);
    }
    return TRUE;
}

