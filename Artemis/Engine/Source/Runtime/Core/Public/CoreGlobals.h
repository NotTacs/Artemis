#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/Core/Public/Logging/LogMacros.h"

DECLARE_LOG_CATEGORY_EXTERN(LogTemp, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogArtemis, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogInventory, Log, Verbose);
DECLARE_LOG_CATEGORY_EXTERN(LogAthenaAIServicePlayerBots, Log, Verbose);
DECLARE_LOG_CATEGORY_EXTERN(LogFort, VeryVerbose, VeryVerbose);
DECLARE_LOG_CATEGORY_EXTERN(LogBackend, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogModuleManager, Log, Verbose);
DECLARE_LOG_CATEGORY_EXTERN(LogFortInventory, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogFortLevelSaveComponent, Verbose, VeryVerbose);
DECLARE_LOG_CATEGORY_EXTERN(LogCreativePlots, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogSidecarDss, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogLivingWorldManager, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogFortAI, Log, All);
DECLARE_LOG_CATEGORY_EXTERN(LogFortLoot, VeryVerbose, Log);
DECLARE_LOG_CATEGORY_EXTERN(LogFortBuilding, VeryVerbose, All);
DECLARE_LOG_CATEGORY_EXTERN(LogNavigation, Log, All);

class CoreGlobals
{
public:
	static void LoadModule();
};