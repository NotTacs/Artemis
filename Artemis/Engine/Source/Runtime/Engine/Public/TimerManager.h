#pragma once
#include "CoreMinimal.h"

typedef TDelegate<void()> FTimerDelegate;

class FTimerManager
{
public:
	FTimerManager() = delete;
	FTimerManager(const FTimerManager&) = delete;
	FTimerManager& operator=(const FTimerManager&) = delete;

	static FTimerManager* Get(const UObject* WorldContextObject);

	void SetTimer(FTimerHandle& InOutHandle, const FTimerDelegate& InDelegate, float InRate, bool InbLoop, float InFirstDelay = -1.f);
	void ClearTimer(FTimerHandle& InHandle);
	bool IsTimerActive(FTimerHandle InHandle);
	bool IsTimerPaused(FTimerHandle InHandle);
	bool TimerExists(FTimerHandle InHandle);

private:
	void* FindTimer(const FTimerHandle& InHandle);
	void InternalClearTimer(FTimerHandle InHandle);
};