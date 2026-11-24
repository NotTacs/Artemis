#include "pch.h"
#include "../Public/ControlFlowManager.h"

int32 FConcurrentControlFlows::UnnamedControlConcurrencyFlowCounter = 0;

FConcurrencySubFlowContainer::FConcurrencySubFlowContainer(const FString& DebugName)
	: bHasBeenExecuted(false)
	, bHasBeenCancelled(false)
	, SubFlow(MakeShared<FControlFlow>(DebugName))
{
}

TSharedRef<FControlFlow> FConcurrencySubFlowContainer::GetControlFlow() const
{
	return SubFlow;
}

void FConcurrencySubFlowContainer::Execute()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlowContainer - Executing %s"), *SubFlow->DebugName);

	if (ensureAlways(!IsCompleteOrCancelled()))
	{
		bHasBeenExecuted = true;
		SubFlow->ExecuteFlow();
	}
}

void FConcurrencySubFlowContainer::Cancel()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlowContainer - Cancelling %s"), *SubFlow->DebugName);

	bHasBeenCancelled = true;

	if (SubFlow->CurrentNode.IsValid())
	{
		SubFlow->CurrentNode->CancelFlow();
	}
}

const FString& FConcurrencySubFlowContainer::GetDebugName() const
{
	return SubFlow->DebugName;
}

bool FConcurrencySubFlowContainer::HasBeenExecuted() const
{
	return bHasBeenExecuted;
}

bool FConcurrencySubFlowContainer::HasBeenCancelled() const
{
	return bHasBeenCancelled;
}

bool FConcurrencySubFlowContainer::IsCompleteOrCancelled() const
{
	return (bHasBeenExecuted && !SubFlow->IsRunning()) || bHasBeenCancelled;
}

TDelegate<void (void)>& FConcurrencySubFlowContainer::OnComplete()
{
	return SubFlow->OnCompleteDelegate;
}

TDelegate<void (void)>& FConcurrencySubFlowContainer::OnExecutedWithoutAnyNodes()
{
	return SubFlow->OnExecutedWithoutAnyNodesDelegate;
}

TDelegate<void (void)>& FConcurrencySubFlowContainer::OnCancelled()
{
	return SubFlow->OnCancelledDelegate;
}

FConcurrentControlFlows::FConcurrentControlFlows()
	: bCancelAllHasBegun(false)
{
}

FConcurrentControlFlows::~FConcurrentControlFlows()
{
	ConcurrentFlows.Empty();
}

FControlFlow& FConcurrentControlFlows::AddOrGetProng(int32 InIdentifier, const FString& DebugSubFlowName)
{
	return AddOrGetFlow(InIdentifier, DebugSubFlowName);
}

FControlFlow& FConcurrentControlFlows::AddOrGetFlow(int32 InIdentifier, const FString& DebugSubFlowName)
{
	if (!ConcurrentFlows.Contains(InIdentifier))
	{
		const FString NewFlowName = DebugSubFlowName.Len() > 0 ? DebugSubFlowName : FString(TEXT("UnnamedConcurrencySubFlow_")) + FString::FromInt(UnnamedControlConcurrencyFlowCounter++);

		TSharedRef<FConcurrencySubFlowContainer> NewConcurrentFlow = MakeShared<FConcurrencySubFlowContainer>(NewFlowName);
		NewConcurrentFlow->OnComplete().BindSP(SharedThis(this), &FConcurrentControlFlows::HandleConcurrentFlowCompleted, InIdentifier);
		NewConcurrentFlow->OnExecutedWithoutAnyNodes().BindSP(SharedThis(this), &FConcurrentControlFlows::HandleConcurrentFlowCompleted, InIdentifier);
		NewConcurrentFlow->OnCancelled().BindSP(SharedThis(this), &FConcurrentControlFlows::HandleConcurrentFlowCancelled, InIdentifier);

		ConcurrentFlows.Add(InIdentifier, NewConcurrentFlow);
	}

	return (*ConcurrentFlows.Find(InIdentifier))->GetControlFlow().Get();
}

void FConcurrentControlFlows::Execute()
{
	ensureAlways(!HasAnySubFlowBeenExecuted());

	bool bHasExecutedAnything = false;

	for (TPair<int32, TSharedRef<FConcurrencySubFlowContainer>>& ConcurrentFlow : ConcurrentFlows)
	{
		UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlow::Execute - Executing Subflow %s"), *ConcurrentFlow.Value()->GetDebugName());

		bHasExecutedAnything = true;
		ConcurrentFlow.Value()->Execute();

		if (bCancelAllHasBegun)
		{
			break;
		}
	}

	if (!bHasExecutedAnything)
	{
		ensureAlways(ConcurrentFlows.Num() <= 0);
		OnAllCompleted();
	}
}

void FConcurrentControlFlows::CancelAll()
{
	if (bCancelAllHasBegun)
	{
		return;
	}

	UE_LOG(LogControlFlows, Verbose, TEXT("FConcurrentControlFlows::CancelAll() called"));

	bCancelAllHasBegun = true;

	for (TPair<int32, TSharedRef<FConcurrencySubFlowContainer>>& ConcurrentFlow : ConcurrentFlows)
	{
		ConcurrentFlow.Value()->Cancel();
	}

	OnAllCancelled();
}

void FConcurrentControlFlows::HandleConcurrentFlowCompleted(int32 FlowIndex)
{
	check(ConcurrentFlows.Contains(FlowIndex));

	UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlow Finished: %s"), *(*ConcurrentFlows.Find(FlowIndex))->GetDebugName());

	if (!bCancelAllHasBegun)
	{
		if (AreAllSubFlowsCompletedOrCancelled())
		{
			OnAllCompleted();
		}
		else
		{
			UE_LOG(LogControlFlows, Verbose, TEXT("Other flows are still running"));
		}
	}
}

void FConcurrentControlFlows::HandleConcurrentFlowCancelled(int32 FlowIndex)
{
	check(ConcurrentFlows.Contains(FlowIndex));

	UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlow Cancelled %s"), *(*ConcurrentFlows.Find(FlowIndex))->GetDebugName());

	if (!bCancelAllHasBegun)
	{
		HandleConcurrentFlowCompleted(FlowIndex);
	}
}

bool FConcurrentControlFlows::AreAllSubFlowsCompletedOrCancelled() const
{
	for (const TPair<int32, TSharedRef<FConcurrencySubFlowContainer>>& ConcurrentFlow : ConcurrentFlows)
	{
		if (!ConcurrentFlow.Value()->IsCompleteOrCancelled())
		{
			return false;
		}
	}

	return true;
}

bool FConcurrentControlFlows::HasAnySubFlowBeenExecuted() const
{
	for (const TPair<int32, TSharedRef<FConcurrencySubFlowContainer>>& ConcurrentFlow : ConcurrentFlows)
	{
		if (ConcurrentFlow.Value()->HasBeenExecuted())
		{
			return true;
		}
	}

	return false;
}

void FConcurrentControlFlows::OnAllCompleted()
{
	UE_LOG(LogControlFlows, Verbose, TEXT("ConcurrentControlFlow::OnAllCompleted()"));

	ConcurrentFlows.Empty();
	OnConcurrencyCompleted.ExecuteIfBound();
}

void FConcurrentControlFlows::OnAllCancelled()
{
	ConcurrentFlows.Empty();
	OnConcurrencyCancelled.ExecuteIfBound();
}
