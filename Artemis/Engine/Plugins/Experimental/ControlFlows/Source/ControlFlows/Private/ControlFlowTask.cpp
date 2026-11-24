#include "pch.h"
#include "../Public/ControlFlowManager.h"

FControlFlowSubTaskBase::FControlFlowSubTaskBase(const FString& TaskName)
{
}

void FControlFlowSubTaskBase::Execute()
{
	TaskCompleteCallback.ExecuteIfBound();
}

void FControlFlowSubTaskBase::Cancel()
{
	TaskCancelledCallback.ExecuteIfBound();
}

FControlFlowSimpleSubTask::FControlFlowSimpleSubTask(const FString& TaskName, TSharedRef<FControlFlow> FlowOwner)
	: FControlFlowSubTaskBase(TaskName)
	, TaskFlow(FlowOwner)
{
}

void FControlFlowSimpleSubTask::Execute()
{
	if (TaskPopulator.IsBound() && TaskFlow.IsValid())
	{
		TaskFlow->OnComplete().BindSP(SharedThis(this), &FControlFlowSimpleSubTask::CompletedSubTask);
		TaskFlow->OnExecutedWithoutAnyNodes().BindSP(SharedThis(this), &FControlFlowSimpleSubTask::CompletedSubTask);
		TaskFlow->OnCancelled().BindSP(SharedThis(this), &FControlFlowSimpleSubTask::CancelledSubTask);

		TaskPopulator.Execute(TaskFlow.ToSharedRef());

		ensure(!TaskFlow->IsRunning());

		TaskFlow->ExecuteFlow();
	}
	else
	{
		UE_LOG(LogControlFlows, Error, TEXT("ControlFlow - Executed Sub Task (%s) without proper set up"), *DebugName);

		TaskCompleteCallback.ExecuteIfBound();
	}
}

void FControlFlowSimpleSubTask::Cancel()
{
	if (TaskFlow.IsValid() && TaskFlow->IsRunning())
	{
		TaskFlow->CancelFlow();
	}
	else
	{
		TaskCancelledCallback.ExecuteIfBound();
	}
}

void FControlFlowSimpleSubTask::CompletedSubTask()
{
	TaskCompleteCallback.ExecuteIfBound();
}

void FControlFlowSimpleSubTask::CancelledSubTask()
{
	TaskCancelledCallback.ExecuteIfBound();
}

FControlFlowTask_Loop::FControlFlowTask_Loop(TDelegate<bool (void)>& TaskCompleteDelegate, const FString& TaskName, TSharedRef<FControlFlow> FlowOwner)
	: FControlFlowSimpleSubTask(TaskName, FlowOwner)
	, TaskCompleteDecider(TaskCompleteDelegate)
{
}

void FControlFlowTask_Loop::Execute()
{
	if (TaskPopulator.IsBound() && TaskCompleteDecider.IsBound())
	{
		if (TaskFlow.IsValid())
		{
			TaskFlow->OnComplete().BindSP(SharedThis(this), &FControlFlowTask_Loop::CompletedLoop);
			TaskFlow->OnExecutedWithoutAnyNodes().BindSP(SharedThis(this), &FControlFlowTask_Loop::CompletedLoop);
			TaskFlow->OnCancelled().BindSP(SharedThis(this), &FControlFlowTask_Loop::CancelledLoop);

			TaskPopulator.Execute(TaskFlow.ToSharedRef());

			TaskFlow->ExecuteFlow();
			return;
		}
	}
	else
	{
		UE_LOG(LogControlFlows, Error, TEXT("ControlFlow - Executed Loop (%s) without proper bound delegates"), *DebugName);
	}

	CompletedLoop();
}

void FControlFlowTask_Loop::Cancel()
{
	if (TaskFlow.IsValid() && TaskFlow->IsRunning())
	{
		TaskFlow->CancelFlow();
	}
	else
	{
		CancelledLoop();
	}
}

void FControlFlowTask_Loop::CompletedLoop()
{
	if (TaskCompleteDecider.IsBound() && !TaskCompleteDecider.Execute())
	{
		Execute();
	}
	else
	{
		TaskCompleteCallback.ExecuteIfBound();
	}
}

void FControlFlowTask_Loop::CancelledLoop()
{
	TaskCancelledCallback.ExecuteIfBound();
}

FControlFlowTask_BranchLegacy::FControlFlowTask_BranchLegacy(TDelegate<int32 (void)>& BranchDecider, const FString& TaskName)
	: FControlFlowSubTaskBase(TaskName)
	, BranchDelegate(BranchDecider)
	, SelectedBranch(INDEX_NONE)
{
}

FControlFlowTask_BranchLegacy::~FControlFlowTask_BranchLegacy()
{
	Branches.Empty();
}

TDelegate<void (void)>& FControlFlowTask_BranchLegacy::QueueFunction(int32 BranchIndex, const FString& FlowNodeDebugName)
{
	return GetOrAddBranch(BranchIndex)->QueueFunction(FlowNodeDebugName);
}

TDelegate<void (TSharedRef<FControlFlowNode>)>& FControlFlowTask_BranchLegacy::QueueWait(int32 BranchIndex, const FString& FlowNodeDebugName)
{
	return GetOrAddBranch(BranchIndex)->QueueWait(FlowNodeDebugName);
}

TDelegate<void (TSharedRef<FControlFlow>)>& FControlFlowTask_BranchLegacy::QueueControlFlow(int32 BranchIndex, const FString& TaskName, const FString& FlowNodeDebugName)
{
	return GetOrAddBranch(BranchIndex)->QueueControlFlow(TaskName, FlowNodeDebugName);
}

TSharedRef<FControlFlowTask_BranchLegacy> FControlFlowTask_BranchLegacy::QueueBranch(int32 BranchIndex, TDelegate<int32 (void)>& BranchDecider, const FString& TaskName, const FString& FlowNodeDebugName)
{
	return GetOrAddBranch(BranchIndex)->QueueBranch(BranchDecider, TaskName, FlowNodeDebugName);
}

TDelegate<void (TSharedRef<FControlFlow>)>& FControlFlowTask_BranchLegacy::QueueLoop(int32 BranchIndex, TDelegate<bool (void)>& InLoopCompleteDelegate, const FString& TaskName, const FString& FlowNodeDebugName)
{
	return GetOrAddBranch(BranchIndex)->QueueLoop(InLoopCompleteDelegate, TaskName, FlowNodeDebugName);
}

void FControlFlowTask_BranchLegacy::Execute()
{
	if (BranchDelegate.IsBound())
	{
		SelectedBranch = BranchDelegate.Execute();

		TSharedRef<FControlFlow> FlowToExecute = GetOrAddBranch(SelectedBranch);
		FlowToExecute->OnComplete().BindSP(SharedThis(this), &FControlFlowTask_BranchLegacy::HandleBranchCompleted);
		FlowToExecute->OnExecutedWithoutAnyNodes().BindSP(SharedThis(this), &FControlFlowTask_BranchLegacy::HandleBranchCompleted);
		FlowToExecute->OnCancelled().BindSP(SharedThis(this), &FControlFlowTask_BranchLegacy::HandleBranchCancelled);

		FlowToExecute->ExecuteFlow();
	}
	else
	{
		HandleBranchCompleted();
	}
}

void FControlFlowTask_BranchLegacy::Cancel()
{
	TSharedRef<FControlFlow>* SelectedFlow = Branches.Find(SelectedBranch);

	if (SelectedFlow && (*SelectedFlow)->IsRunning())
	{
		(*SelectedFlow)->CancelFlow();
	}
	else
	{
		HandleBranchCancelled();
	}
}

TSharedRef<FControlFlow> FControlFlowTask_BranchLegacy::GetOrAddBranch(int32 BranchIndex)
{
	if (!Branches.Contains(BranchIndex))
	{
		Branches.Add(BranchIndex, MakeShared<FControlFlow>());
	}

	return *Branches.Find(BranchIndex);
}

void FControlFlowTask_BranchLegacy::HandleBranchCompleted()
{
	Branches.Empty();
	TaskCompleteCallback.ExecuteIfBound();
}

void FControlFlowTask_BranchLegacy::HandleBranchCancelled()
{
	Branches.Empty();
	TaskCancelledCallback.ExecuteIfBound();
}

FControlFlowTask_Branch::FControlFlowTask_Branch(const FString& TaskName)
	: FControlFlowSubTaskBase(TaskName)
{
}

void FControlFlowTask_Branch::Execute()
{
	if (BranchDelegate.IsBound() && !SelectedBranchFlow.IsValid())
	{
		TSharedRef<FControlFlowBranch> BranchDefinitions = MakeShared<FControlFlowBranch>();

		const int32 SelectedBranch = BranchDelegate.Execute(BranchDefinitions);

		if (TSharedRef<FControlFlow>* FoundBranch = BranchDefinitions->Branches.Find(SelectedBranch))
		{
			SelectedBranchFlow = *FoundBranch;

			SelectedBranchFlow->OnComplete().BindSP(SharedThis(this), &FControlFlowTask_Branch::HandleBranchCompleted);
			SelectedBranchFlow->OnExecutedWithoutAnyNodes().BindSP(SharedThis(this), &FControlFlowTask_Branch::HandleBranchCompleted);
			SelectedBranchFlow->OnCancelled().BindSP(SharedThis(this), &FControlFlowTask_Branch::HandleBranchCancelled);

			ensure(!BranchDefinitions->IsAnyBranchRunning());

			SelectedBranchFlow->ExecuteFlow();
		}
		else
		{
			ensure(false);
			HandleBranchCompleted();
		}
	}
	else
	{
		ensure(false);
		HandleBranchCompleted();
	}
}

void FControlFlowTask_Branch::Cancel()
{
	if (ensure(SelectedBranchFlow.IsValid()) && SelectedBranchFlow->IsRunning())
	{
		SelectedBranchFlow->CancelFlow();
	}
	else
	{
		HandleBranchCancelled();
	}
}

void FControlFlowTask_Branch::HandleBranchCompleted()
{
	SelectedBranchFlow.Reset();
	BranchDelegate.Unbind();
	TaskCompleteCallback.ExecuteIfBound();
}

void FControlFlowTask_Branch::HandleBranchCancelled()
{
	SelectedBranchFlow.Reset();
	BranchDelegate.Unbind();
	TaskCancelledCallback.ExecuteIfBound();
}

FControlFlowTask_ConcurrentFlows::FControlFlowTask_ConcurrentFlows(const FString& TaskName)
	: FControlFlowSubTaskBase(TaskName)
{
}

void FControlFlowTask_ConcurrentFlows::Execute()
{
	if (ConcurrentFlowDelegate.IsBound() && !ConcurrentFlows.IsValid())
	{
		ConcurrentFlows = MakeShared<FConcurrentControlFlows>();
		ConcurrentFlows->OnConcurrencyCompleted.BindSP(SharedThis(this), &FControlFlowTask_ConcurrentFlows::HandleConcurrentFlowsCompleted);
		ConcurrentFlows->OnConcurrencyCancelled.BindSP(SharedThis(this), &FControlFlowTask_ConcurrentFlows::HandleConcurrentFlowsCancelled);

		ConcurrentFlowDelegate.Execute(ConcurrentFlows.ToSharedRef());

		ConcurrentFlows->Execute();
	}
	else
	{
		ensure(false);
		HandleConcurrentFlowsCompleted();
	}
}

void FControlFlowTask_ConcurrentFlows::Cancel()
{
	if (ConcurrentFlows.IsValid())
	{
		ConcurrentFlows->CancelAll();
	}
	else
	{
		HandleConcurrentFlowsCancelled();
	}
}

void FControlFlowTask_ConcurrentFlows::HandleConcurrentFlowsCompleted()
{
	ConcurrentFlowDelegate.Unbind();
	TaskCompleteCallback.ExecuteIfBound();
}

void FControlFlowTask_ConcurrentFlows::HandleConcurrentFlowsCancelled()
{
	ConcurrentFlowDelegate.Unbind();
	TaskCancelledCallback.ExecuteIfBound();
}
