#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"

class FControlFlowSubTaskBase : public TSharedFromThis<FControlFlowSubTaskBase>
{
	friend struct FControlFlow;
	friend class FControlFlowNode_Task;

public:
	FControlFlowSubTaskBase(const FString& TaskName);
	virtual ~FControlFlowSubTaskBase() {}

protected:
	virtual void Execute();
	virtual void Cancel();

	TDelegate<void (void)> TaskCompleteCallback;
	TDelegate<void (void)> TaskCancelledCallback;
	FString DebugName;
};

class FControlFlowSimpleSubTask : public FControlFlowSubTaskBase
{
	friend struct FControlFlow;

public:
	FControlFlowSimpleSubTask(const FString& TaskName, TSharedRef<FControlFlow> FlowOwner);

protected:
	virtual void Execute() override;
	virtual void Cancel() override;

	TDelegate<void (TSharedRef<FControlFlow>)> TaskPopulator;
	TSharedPtr<FControlFlow> TaskFlow;

private:
	void CompletedSubTask();
	void CancelledSubTask();
};

class FControlFlowTask_Loop : public FControlFlowSimpleSubTask
{
	friend struct FControlFlow;

public:
	FControlFlowTask_Loop(TDelegate<bool (void)>& TaskCompleteDelegate, const FString& TaskName, TSharedRef<FControlFlow> FlowOwner);

protected:
	virtual void Execute() override;
	virtual void Cancel() override;

private:
	void CompletedLoop();
	void CancelledLoop();

	TDelegate<bool (void)> TaskCompleteDecider;
};

class FControlFlowTask_BranchLegacy : public FControlFlowSubTaskBase
{
	friend struct FControlFlow;

public:
	FControlFlowTask_BranchLegacy(TDelegate<int32 (void)>& BranchDecider, const FString& TaskName);
	virtual ~FControlFlowTask_BranchLegacy() override;

	TDelegate<void (void)>& QueueFunction(int32 BranchIndex, const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlowNode>)>& QueueWait(int32 BranchIndex, const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlow>)>& QueueControlFlow(int32 BranchIndex, const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TSharedRef<FControlFlowTask_BranchLegacy> QueueBranch(int32 BranchIndex, TDelegate<int32 (void)>& BranchDecider, const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlow>)>& QueueLoop(int32 BranchIndex, TDelegate<bool (void)>& InLoopCompleteDelegate, const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));

protected:
	virtual void Execute() override;
	virtual void Cancel() override;

private:
	TSharedRef<FControlFlow> GetOrAddBranch(int32 BranchIndex);
	void HandleBranchCompleted();
	void HandleBranchCancelled();

	TDelegate<int32 (void)> BranchDelegate;
	TMap<int32, TSharedRef<FControlFlow>> Branches;
	int32 SelectedBranch;
};

class FControlFlowTask_Branch : public FControlFlowSubTaskBase
{
	friend struct FControlFlow;

public:
	FControlFlowTask_Branch(const FString& TaskName);

protected:
	virtual void Execute() override;
	virtual void Cancel() override;

private:
	void HandleBranchCompleted();
	void HandleBranchCancelled();

	TDelegate<int32 (TSharedRef<FControlFlowBranch>)> BranchDelegate;
	TSharedPtr<FControlFlow> SelectedBranchFlow;
};

class FControlFlowTask_ConcurrentFlows : public FControlFlowSubTaskBase
{
	friend struct FControlFlow;

public:
	FControlFlowTask_ConcurrentFlows(const FString& TaskName);

protected:
	virtual void Execute() override;
	virtual void Cancel() override;

private:
	void HandleConcurrentFlowsCompleted();
	void HandleConcurrentFlowsCancelled();

	TDelegate<void (TSharedRef<FConcurrentControlFlows>)> ConcurrentFlowDelegate;
	TSharedPtr<FConcurrentControlFlows> ConcurrentFlows;
};
