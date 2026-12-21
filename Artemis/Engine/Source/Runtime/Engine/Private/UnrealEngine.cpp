#include "pch.h"
#include "../Classes/Engine/Engine.h"
#include "../Classes/Kismet/MemoryLibrary.h"
#include "../Classes/Engine/World.h"
#include "../../Core/Public/Modules/ModuleManager.h"
#include "FortniteGame/Source/FortniteGame/Public/FortGameInstance.h"
#include "Engine\Source\Runtime\Core\Public\Misc\CommandLine.h"

static void (*LoadMapUWorldListenOriginal)(int64 a1, int64 a2, int64 a3, wchar_t** URLAsStrPtr);
static void (*MakeURL)(FURL* URL, FURL* Base, const TCHAR* TextURL, ETravelType Type) =
	decltype(MakeURL)(InSDKUtils::GetImageBase() + 0x1D9B2C8); // its actually a constructor of FURL so if u want u can put it in the sdk

void LoadMapUWorldListen(int64 a1, int64 a2, int64 a3, wchar_t** URLAsStrPtr)
{
    FURL URL;
    MakeURL(&URL, nullptr, *URLAsStrPtr, ETravelType::TRAVEL_Absolute);

    if (!World::Listen(UGameEngine::GetEngine()->GameViewport->World /* u can use gworld if u want */, URL))
    {
        LoadMapUWorldListenOriginal(a1, a2, a3, URLAsStrPtr);
    }
}

bool __fastcall Engine::LoadMap(__int64 a1, unsigned __int8* a2, __int64 a3, wchar_t* a4, __int64 a5) // pls remove this i had to keep it for compilation and cuz im editing in browser i can only edit 1 file
{
    return false;
}

void Engine::Init(UEngine* __this, void* InEngineLoop)
{
    Originals::Init(__this, InEngineLoop);
    UE_LOG(LogModuleManager, Verbose, TEXT("Loading all modules..."));
    FModuleManager::LoadAllModules();
}

void Engine::InitEngine()
{
    FortGameInstance::LoadModule();
    FMemoryLibrary::DetourHook(0x7A4891C, LoadMapUWorldListen, LoadMapUWorldListenOriginal); 
    FMemoryLibrary::DetourHook(0x1ac8cb4, Init, Originals::Init); /*SOMEONE TELL ME IF IM WRONG BUT WOULD SETTING GISCLIENT TOO EARLY CAUSE A CRASH*/
}
