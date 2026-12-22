#include "pch.h"
#include "../../Public/CoreGlobals.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

DEFINE_LOG_CATEGORY(LogTemp);
DEFINE_LOG_CATEGORY(LogArtemis);
DEFINE_LOG_CATEGORY(LogInventory);
DEFINE_LOG_CATEGORY(LogAthenaAIServicePlayerBots);
DEFINE_LOG_CATEGORY(LogFort);
DEFINE_LOG_CATEGORY(LogBackend);
DEFINE_LOG_CATEGORY(LogModuleManager);
DEFINE_LOG_CATEGORY(LogFortInventory);
DEFINE_LOG_CATEGORY(LogFortLevelSaveComponent);
DEFINE_LOG_CATEGORY(LogCreativePlots);
DEFINE_LOG_CATEGORY(LogSidecarDss);
DEFINE_LOG_CATEGORY(LogLivingWorldManager);
DEFINE_LOG_CATEGORY(LogFortAI);
DEFINE_LOG_CATEGORY(LogFortLoot);
DEFINE_LOG_CATEGORY(LogFortBuilding);
DEFINE_LOG_CATEGORY(LogNavigation);

void CoreGlobals::LoadModule()
{
	FMemoryLibrary::Set<bool>(0xB30CF9F, false); //GIsClient
	FMemoryLibrary::Set<bool>(0xB30CF9D, true); //GISServer
	FMemoryLibrary::Set<uint8>(0xB369468, 7); //LogPlaysetLevelStream
	FMemoryLibrary::Set<uint8>(0xB367A30, 7); //LogFortPlaysetItemDefinition
	FMemoryLibrary::SetByte<uint8>(0xD603F9, 0); //FAsyncPackage2::Event_ProcessExportBundle NotForClient
	FMemoryLibrary::SetByte<uint8>(0x17DFBD5, 0xEB); //ULevelSaveRecord::Serialize Clear
}