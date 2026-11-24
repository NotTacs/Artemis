#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"

class FControlFlowBranch : public TSharedFromThis<FControlFlowBranch>
{
	friend class FControlFlowTask_Branch;

public:
	~FControlFlowBranch();

	FControlFlow& AddOrGetBranch(const int32& InKey, const FString& DebugBranchName = TEXT(""));

private:
	bool IsAnyBranchRunning() const;

	TMap<int32, TSharedRef<FControlFlow>> Branches;

	static int32 UnnamedBranchCounter;
};
