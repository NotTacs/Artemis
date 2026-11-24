#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"

class FConcurrencySubFlowContainer : public TSharedFromThis<FConcurrencySubFlowContainer>
{
	friend class FConcurrentControlFlows;

public:
	FConcurrencySubFlowContainer(const FString& DebugName);

	TSharedRef<FControlFlow> GetControlFlow() const;

private:
	void Execute();
	void Cancel();

	const FString& GetDebugName() const;
	bool HasBeenExecuted() const;
	bool HasBeenCancelled() const;
	bool IsCompleteOrCancelled() const;

	TDelegate<void (void)>& OnComplete();
	TDelegate<void (void)>& OnExecutedWithoutAnyNodes();
	TDelegate<void (void)>& OnCancelled();

	bool bHasBeenExecuted;
	bool bHasBeenCancelled;
	TSharedRef<FControlFlow> SubFlow;
};

class FConcurrentControlFlows : public TSharedFromThis<FConcurrentControlFlows>
{
	friend class FControlFlowTask_ConcurrentFlows;

public:
	FConcurrentControlFlows();
	~FConcurrentControlFlows();

	FControlFlow& AddOrGetProng(int32 InIdentifier, const FString& DebugSubFlowName = TEXT(""));

private:
	FControlFlow& AddOrGetFlow(int32 InIdentifier, const FString& DebugSubFlowName);

	void Execute();
	void CancelAll();

	void HandleConcurrentFlowCompleted(int32 FlowIndex);
	void HandleConcurrentFlowCancelled(int32 FlowIndex);

	bool AreAllSubFlowsCompletedOrCancelled() const;
	bool HasAnySubFlowBeenExecuted() const;

	void OnAllCompleted();
	void OnAllCancelled();

	TDelegate<void (void)> OnConcurrencyCompleted;
	TDelegate<void (void)> OnConcurrencyCancelled;
	bool bCancelAllHasBegun;
	TMap<int32, TSharedRef<FConcurrencySubFlowContainer>> ConcurrentFlows;

	static int32 UnnamedControlConcurrencyFlowCounter;
};
