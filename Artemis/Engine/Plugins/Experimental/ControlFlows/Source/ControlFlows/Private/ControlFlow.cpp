#include "pch.h"
#include "../Public/ControlFlowManager.h"

#define MAX_FLOW_LOOPS 10000

DEFINE_LOG_CATEGORY(LogControlFlows);

int32 FControlFlow::UnnamedControlFlowCounter = 0;

FControlFlow::FControlFlow(const FString& FlowDebugName)
	: UnnamedNodeCounter(0)
{
	if (!FlowDebugName.IsEmpty())
	{
		DebugName = FlowDebugName;
	}
	else
	{
		DebugName = FString(TEXT("ControlFlow_")) + FString::FormatAsNumber(UnnamedControlFlowCounter);
		UnnamedControlFlowCounter++;
	}
}

void FControlFlow::CancelFlow()
{
	if (CurrentNode.IsValid())
	{
		CurrentNode->CancelFlow();
	}
	else
	{
		OnCancelledDelegate.ExecuteIfBound();
		FControlFlowStatics::CheckForInvalidFlows();
	}
}

void FControlFlow::ExecuteFlow()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s (ExecuteFlow)"), *DebugName);

	if (ensureAlwaysMsgf(!CurrentNode.IsValid(), TEXT("Flow is already running! Or perhaps there are multiple instances of owning class? All flows should have a unique ID.")))
	{
		FControlFlowStatics::HandleControlFlowStartedNotification(SharedThis(this));

		SubFlowStack_ForDebugging.Push(SharedThis(this));

		if (FlowQueue.Num() > 0)
		{
			ExecuteNextNodeInQueue();
		}
		else
		{
			OnExecutedWithoutAnyNodesDelegate.ExecuteIfBound();
			FControlFlowStatics::CheckForInvalidFlows();
		}

		SubFlowStack_ForDebugging.Pop();
	}

	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s (ExecuteFlow Completed)"), *DebugName);
}

void FControlFlow::ExecuteNextNodeInQueue()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s (ExecuteNextInQueue)"), *(GetFlowPath().Append(DebugName)));

	CurrentNode = FlowQueue[0];
	FlowQueue.RemoveAt(0);

	CurrentNode->Execute();
}

void FControlFlow::ExecuteNode(TSharedRef<FControlFlowNode_SelfCompleting> SelfCompletingNode)
{
	SelfCompletingNode->Process.ExecuteIfBound();

	if (SelfCompletingNode->bCancelled)
	{
		FlowQueue.Reset();
		OnCancelledDelegate.ExecuteIfBound();
		FControlFlowStatics::CheckForInvalidFlows();
	}
	else
	{
		SelfCompletingNode->ContinueFlow();
	}
}

FString FControlFlow::FormatOrGetNewNodeDebugName(const FString& FlowNodeDebugName)
{
	if (!FlowNodeDebugName.IsEmpty())
	{
		return FlowNodeDebugName;
	}

	return FString(TEXT("UnnamedNode_")) + FString::FromInt(UnnamedNodeCounter++);
}

TOptional<FString> FControlFlow::GetCurrentStepDebugName() const
{
	if (!CurrentNode.IsValid())
	{
		return TOptional<FString>();
	}

	if (CurrentlyRunningTask.IsValid())
	{
		return CurrentlyRunningTask->GetNodeName();
	}

	return CurrentNode->GetNodeName();
}

FString FControlFlow::GetFlowPath() const
{
	FString FlowPath;
	int32 RepeatCount = 0;

	for (int32 Index = 0; Index < SubFlowStack_ForDebugging.Num() - 1; ++Index)
	{
		if (SubFlowStack_ForDebugging[Index] == SubFlowStack_ForDebugging[Index + 1])
		{
			++RepeatCount;

			if (Index + 1 == SubFlowStack_ForDebugging.Num())
			{
				FlowPath += SubFlowStack_ForDebugging[Index]->DebugName + TEXT("(x") + FString::FromInt(RepeatCount + 1) + TEXT(").");
			}
		}
		else
		{
			FlowPath += SubFlowStack_ForDebugging[Index]->DebugName + TEXT("(x") + FString::FromInt(RepeatCount + 1) + TEXT(").");
			RepeatCount = 0;
		}
	}

	return FlowPath;
}

int32 FControlFlow::GetRepeatedFlowCount() const
{
	int32 RepeatCount = 0;

	for (int32 Index = SubFlowStack_ForDebugging.Num() - 1; Index > -1; --Index)
	{
		if (SubFlowStack_ForDebugging[Index] == SharedThis(this))
		{
			++RepeatCount;
		}
		else
		{
			break;
		}
	}

	return RepeatCount;
}

void FControlFlow::HandleControlFlowNodeCompleted(TSharedRef<const FControlFlowNode> NodeCompleted)
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s%s(x%d).%s (FlowControlNodeCompleted)"), *GetFlowPath(), *DebugName, GetRepeatedFlowCount(), *NodeCompleted->GetNodeName());

	SubFlowStack_ForDebugging.Push(SharedThis(this));

	if (ensure(CurrentNode.IsValid() && &NodeCompleted.Get() == CurrentNode.Get()))
	{
		const bool bWasCancelled = NodeCompleted->bCancelled;

		CurrentNode.Reset();
		CurrentlyRunningTask.Reset();

		if (FlowQueue.Num() > 0)
		{
			if (ensure(SubFlowStack_ForDebugging.Num() < MAX_FLOW_LOOPS))
			{
				if (bWasCancelled)
				{
					CurrentNode = FlowQueue[0];
					FlowQueue.RemoveAt(0);
					CurrentNode->CancelFlow();
				}
				else
				{
					ExecuteNextNodeInQueue();
				}
			}
			else
			{
				UE_LOG(LogControlFlows, Error, TEXT("ControlFlow - Hit maximum Flow loops. Is there an infinite recursion somewhere?"));
			}
		}
		else
		{
			if (bWasCancelled)
			{
				OnCancelledDelegate.ExecuteIfBound();
			}
			else
			{
				OnCompleteDelegate.ExecuteIfBound();
			}

			FControlFlowStatics::CheckForInvalidFlows();
		}
	}

	SubFlowStack_ForDebugging.Pop();
}

void FControlFlow::HandleOnTaskCancelled()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Cancelling %s%s (TaskCancelled)"), *GetFlowPath(), *DebugName);

	if (CurrentlyRunningTask.IsValid())
	{
		CurrentlyRunningTask->CompleteCancelFlow();
	}
}

void FControlFlow::HandleOnTaskComplete()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s%s (TaskComplete)"), *GetFlowPath(), *DebugName);

	if (CurrentlyRunningTask.IsValid())
	{
		CurrentlyRunningTask->ContinueFlow();
	}
}

void FControlFlow::HandleTaskNodeCancelled(TSharedRef<FControlFlowNode_Task> TaskNode)
{
	CurrentlyRunningTask = TaskNode;

	TaskNode->GetFlowTask()->TaskCompleteCallback.BindSP(SharedThis(this), &FControlFlow::HandleOnTaskComplete);
	TaskNode->GetFlowTask()->TaskCancelledCallback.BindSP(SharedThis(this), &FControlFlow::HandleOnTaskCancelled);
	TaskNode->GetFlowTask()->Cancel();
}

void FControlFlow::HandleTaskNodeExecuted(TSharedRef<FControlFlowNode_Task> TaskNode)
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s%s (ExecuteTask)"), *GetFlowPath(), *DebugName);

	if (ensure(CurrentNode.IsValid() && CurrentNode == TaskNode && !CurrentlyRunningTask.IsValid()))
	{
		CurrentlyRunningTask = TaskNode;
		CurrentNode = CurrentlyRunningTask;

		TaskNode->GetFlowTask()->TaskCompleteCallback.BindSP(SharedThis(this), &FControlFlow::HandleOnTaskComplete);
		TaskNode->GetFlowTask()->TaskCancelledCallback.BindSP(SharedThis(this), &FControlFlow::HandleOnTaskCancelled);
		TaskNode->GetFlowTask()->Execute();
	}
}

void FControlFlow::LogNodeExecution(const FControlFlowNode& NodeExecuted)
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s%s(x%d).%s"), *GetFlowPath(), *DebugName, GetRepeatedFlowCount(), *NodeExecuted.GetNodeName());
}

TSharedRef<FControlFlowTask_BranchLegacy> FControlFlow::QueueBranch(TDelegate<int32 (void)>& BranchDecider, const FString& TaskName, const FString& FlowNodeDebugName)
{
	ensureAlwaysMsgf(false, TEXT("Deprecated. Use 'QueueControlFlowBranch'"));

	TSharedRef<FControlFlowTask_BranchLegacy> NewTask = MakeShared<FControlFlowTask_BranchLegacy>(BranchDecider, TaskName);

	TSharedRef<FControlFlowNode_Task> NewNode = MakeShared<FControlFlowNode_Task>(SharedThis(this), NewTask, FormatOrGetNewNodeDebugName(FlowNodeDebugName));
	NewNode->OnExecuteDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeExecuted);
	NewNode->OnCancelRequestedDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeCancelled);

	FlowQueue.Add(NewNode);

	return NewTask;
}

TDelegate<void (TSharedRef<FConcurrentControlFlows>)>& FControlFlow::QueueConcurrentFlows(const FString& TaskName, const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlowTask_ConcurrentFlows> NewTask = MakeShared<FControlFlowTask_ConcurrentFlows>(TaskName);

	TSharedRef<FControlFlowNode_Task> NewNode = MakeShared<FControlFlowNode_Task>(SharedThis(this), NewTask, FormatOrGetNewNodeDebugName(FlowNodeDebugName));
	NewNode->OnExecuteDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeExecuted);
	NewNode->OnCancelRequestedDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeCancelled);

	FlowQueue.Add(NewNode);

	return NewTask->ConcurrentFlowDelegate;
}

TDelegate<void (TSharedRef<FControlFlow>)>& FControlFlow::QueueControlFlow(const FString& TaskName, const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlow> SubFlow = MakeShared<FControlFlow>(TaskName);
	TSharedRef<FControlFlowSimpleSubTask> NewTask = MakeShared<FControlFlowSimpleSubTask>(TaskName, SubFlow);

	TSharedRef<FControlFlowNode_Task> NewNode = MakeShared<FControlFlowNode_Task>(SharedThis(this), NewTask, FormatOrGetNewNodeDebugName(FlowNodeDebugName));
	NewNode->OnExecuteDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeExecuted);
	NewNode->OnCancelRequestedDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeCancelled);

	FlowQueue.Add(NewNode);

	return NewTask->TaskPopulator;
}

TDelegate<int32 (TSharedRef<FControlFlowBranch>)>& FControlFlow::QueueControlFlowBranch(const FString& TaskName, const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlowTask_Branch> NewTask = MakeShared<FControlFlowTask_Branch>(TaskName);

	TSharedRef<FControlFlowNode_Task> NewNode = MakeShared<FControlFlowNode_Task>(SharedThis(this), NewTask, FormatOrGetNewNodeDebugName(FlowNodeDebugName));
	NewNode->OnExecuteDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeExecuted);
	NewNode->OnCancelRequestedDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeCancelled);

	FlowQueue.Add(NewNode);

	return NewTask->BranchDelegate;
}

TDelegate<void (void)>& FControlFlow::QueueFunction(const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlowNode_SelfCompleting> NewNode = MakeShared<FControlFlowNode_SelfCompleting>(SharedThis(this), FormatOrGetNewNodeDebugName(FlowNodeDebugName));

	FlowQueue.Add(NewNode);

	return NewNode->Process;
}

TDelegate<void (TSharedRef<FControlFlow>)>& FControlFlow::QueueLoop(TDelegate<bool (void)>& LoopCompleteDelgate, const FString& TaskName, const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlow> LoopFlow = MakeShared<FControlFlow>(TaskName);
	TSharedRef<FControlFlowTask_Loop> NewTask = MakeShared<FControlFlowTask_Loop>(LoopCompleteDelgate, TaskName, LoopFlow);

	TSharedRef<FControlFlowNode_Task> NewNode = MakeShared<FControlFlowNode_Task>(SharedThis(this), NewTask, FormatOrGetNewNodeDebugName(FlowNodeDebugName));
	NewNode->OnExecuteDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeExecuted);
	NewNode->OnCancelRequestedDelegate.BindSP(SharedThis(this), &FControlFlow::HandleTaskNodeCancelled);

	FlowQueue.Add(NewNode);

	return NewTask->TaskPopulator;
}

TDelegate<void (TSharedRef<FControlFlowNode>)>& FControlFlow::QueueWait(const FString& FlowNodeDebugName)
{
	TSharedRef<FControlFlowNode_RequiresCallback> NewNode = MakeShared<FControlFlowNode_RequiresCallback>(SharedThis(this), FormatOrGetNewNodeDebugName(FlowNodeDebugName));

	FlowQueue.Add(NewNode);

	return NewNode->Process;
}

void FControlFlow::Reset()
{
	CurrentNode.Reset();
	CurrentlyRunningTask.Reset();
	FlowQueue.Reset();
	SubFlowStack_ForDebugging.Reset();
	UnnamedNodeCounter = 0;
}
