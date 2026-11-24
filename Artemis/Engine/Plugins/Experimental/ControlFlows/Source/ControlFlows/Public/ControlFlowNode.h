#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"

class FControlFlowNode : public TSharedFromThis<FControlFlowNode>
{
	friend struct FControlFlow;

public:
	FControlFlowNode();
	FControlFlowNode(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName);
	virtual ~FControlFlowNode() {}

	void ContinueFlow();
	virtual void CancelFlow();

protected:
	virtual void Execute() {}
	virtual FString GetNodeName() const;

	void LogExecution();

	TWeakPtr<FControlFlow> Parent;
	FString NodeName;
	bool bCancelled;
};

class FControlFlowNode_RequiresCallback : public FControlFlowNode
{
	friend struct FControlFlow;

public:
	FControlFlowNode_RequiresCallback(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName);
	FControlFlowNode_RequiresCallback(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName, const TDelegate<void (TSharedRef<FControlFlowNode>)>& InCallback);

protected:
	virtual void Execute() override;

private:
	TDelegate<void (TSharedRef<FControlFlowNode>)> Process;
};

class FControlFlowNode_SelfCompleting : public FControlFlowNode
{
	friend struct FControlFlow;

public:
	FControlFlowNode_SelfCompleting(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName);
	FControlFlowNode_SelfCompleting(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName, const TDelegate<void (void)>& InCallback);

protected:
	virtual void Execute() override;

private:
	TDelegate<void (void)> Process;
};

class FControlFlowNode_Task : public FControlFlowNode
{
	friend struct FControlFlow;

public:
	FControlFlowNode_Task(TSharedRef<FControlFlow> ControlFlowParent, TSharedRef<FControlFlowSubTaskBase> Module, const FString& FlowNodeDebugName);

	virtual void CancelFlow() override;
	void CompleteCancelFlow();

	TSharedRef<FControlFlowSubTaskBase> GetFlowTask() const { return FlowTask; }

protected:
	virtual void Execute() override;
	virtual FString GetNodeName() const override;

private:
	TDelegate<void (TSharedRef<FControlFlowNode_Task>)> OnExecuteDelegate;
	TDelegate<void (TSharedRef<FControlFlowNode_Task>)> OnCancelRequestedDelegate;
	TSharedRef<FControlFlowSubTaskBase> FlowTask;
};

static_assert(sizeof(FControlFlowNode) == 0x40, "FControlFlowNode must match the 19.10 layout");
static_assert(sizeof(FControlFlowNode_RequiresCallback) == 0x50, "FControlFlowNode_RequiresCallback must match the 19.10 layout");
static_assert(sizeof(FControlFlowNode_SelfCompleting) == 0x50, "FControlFlowNode_SelfCompleting must match the 19.10 layout");
static_assert(sizeof(FControlFlowNode_Task) == 0x70, "FControlFlowNode_Task must match the 19.10 layout");
