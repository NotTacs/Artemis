#include "pch.h"
#include "../Public/TimerManager.h"

FTimerManager* FTimerManager::Get(const UObject* WorldContextObject)
{
	static FTimerManager* (*GetWorldTimerManager)(UWorld* World) = decltype(GetWorldTimerManager)(InSDKUtils::GetImageBase() + 0xd24d28);

	UWorld* World = WorldContextObject ? WorldContextObject->GetWorld() : nullptr;
	return World ? GetWorldTimerManager(World) : nullptr;
}

void FTimerManager::SetTimer(FTimerHandle& InOutHandle, const FTimerDelegate& InDelegate, float InRate, bool InbLoop, float InFirstDelay)
{
	static void (*FTimerUnifiedDelegate__Constructor)(void* __this, const FTimerDelegate* InDelegate) = decltype(FTimerUnifiedDelegate__Constructor)(InSDKUtils::GetImageBase() + 0xeb74a4);
	static void (*FTimerUnifiedDelegate__Destructor)(void* __this) = decltype(FTimerUnifiedDelegate__Destructor)(InSDKUtils::GetImageBase() + 0xeb7ec8);
	static void (*FTimerManager__InternalSetTimer)(FTimerManager* __this, FTimerHandle* InOutHandle, void* InDelegate, float InRate, bool InbLoop, float InFirstDelay) = decltype(FTimerManager__InternalSetTimer)(InSDKUtils::GetImageBase() + 0xba1090);

	alignas(16) uint8 UnifiedDelegate[0x70];
	FTimerUnifiedDelegate__Constructor(UnifiedDelegate, &InDelegate);
	FTimerManager__InternalSetTimer(this, &InOutHandle, UnifiedDelegate, InRate, InbLoop, InFirstDelay);
	FTimerUnifiedDelegate__Destructor(UnifiedDelegate);
}

void FTimerManager::ClearTimer(FTimerHandle& InHandle)
{
	if (FindTimer(InHandle))
	{
		InternalClearTimer(InHandle);
	}

	InHandle.Invalidate();
}

bool FTimerManager::IsTimerActive(FTimerHandle InHandle)
{
	const uint8* TimerData = static_cast<const uint8*>(FindTimer(InHandle));
	return TimerData && TimerData[0x1] != 2;
}

bool FTimerManager::IsTimerPaused(FTimerHandle InHandle)
{
	const uint8* TimerData = static_cast<const uint8*>(FindTimer(InHandle));
	return TimerData && TimerData[0x1] == 2;
}

bool FTimerManager::TimerExists(FTimerHandle InHandle)
{
	return FindTimer(InHandle) != nullptr;
}

void* FTimerManager::FindTimer(const FTimerHandle& InHandle)
{
	static void* (*FTimerManager__FindTimer)(FTimerManager* __this, const FTimerHandle* InHandle) = decltype(FTimerManager__FindTimer)(InSDKUtils::GetImageBase() + 0xba1870);
	return InHandle.IsValid() ? FTimerManager__FindTimer(this, &InHandle) : nullptr;
}

void FTimerManager::InternalClearTimer(FTimerHandle InHandle)
{
	static void (*FTimerManager__InternalClearTimer)(FTimerManager* __this, FTimerHandle InHandle) = decltype(FTimerManager__InternalClearTimer)(InSDKUtils::GetImageBase() + 0xeb7e0c);
	FTimerManager__InternalClearTimer(this, InHandle);
}