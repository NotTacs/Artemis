#pragma once
#include "CoreMinimal.h"

class FNavDataGenerator
{
public:
	virtual ~FNavDataGenerator() = default;
	virtual bool RebuildAll() = 0;
	virtual void EnsureBuildCompletion() = 0;
	virtual void CancelBuild() = 0;
	virtual void TickAsyncBuild(float DeltaSeconds) = 0;
	virtual void OnNavigationBoundsChanged() = 0;
	virtual void RebuildDirtyAreas(const TArray<struct FNavigationDirtyArea>& DirtyAreas) = 0;
	virtual bool IsBuildInProgress(bool bCheckDirtyToo) const = 0;
	virtual bool IsBuildInProgressCheckDirty() const = 0;
	virtual bool GetTimeSliceData(int32& OutNumRemainingBuildTasks, float& OutCurrentBuildTaskDuration) const = 0;
	virtual int32 GetNumRemaningBuildTasks() const = 0;
	virtual int32 GetNumRunningBuildTasks() const = 0;

private:
	uint8 Pad_8[0x10];
};
