#include "pch.h"
#include "../Public/ControlFlowManager.h"

int32 FControlFlowBranch::UnnamedBranchCounter = 0;

FControlFlowBranch::~FControlFlowBranch()
{
	Branches.Empty();
}

FControlFlow& FControlFlowBranch::AddOrGetBranch(const int32& InKey, const FString& DebugBranchName)
{
	if (TSharedRef<FControlFlow>* FoundBranch = Branches.Find(InKey))
	{
		return FoundBranch->Get();
	}

	const FString NewFlowName = DebugBranchName.Len() > 0 ? DebugBranchName : FString(TEXT("UnnamedBranch_")) + FString::FromInt(UnnamedBranchCounter++);

	TSharedRef<FControlFlow> NewControlFlow = MakeShared<FControlFlow>(NewFlowName);
	Branches.Add(InKey, NewControlFlow);

	return NewControlFlow.Get();
}

bool FControlFlowBranch::IsAnyBranchRunning() const
{
	for (const TPair<int32, TSharedRef<FControlFlow>>& Branch : Branches)
	{
		if (Branch.Value()->IsRunning())
		{
			return true;
		}
	}

	return false;
}
