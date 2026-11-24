#include "pch.h"
#include "../Public/ControlFlowManager.h"

FControlFlowNode::FControlFlowNode()
	: bCancelled(false)
{
}

FControlFlowNode::FControlFlowNode(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName)
	: Parent(ControlFlowParent)
	, NodeName(FlowNodeDebugName)
	, bCancelled(false)
{
}

void FControlFlowNode::ContinueFlow()
{
	if (Parent.IsValid())
	{
		Parent.Pin()->HandleControlFlowNodeCompleted(AsShared());
	}
}

void FControlFlowNode::CancelFlow()
{
	if (Parent.IsValid())
	{
		bCancelled = true;
		Parent.Pin()->HandleControlFlowNodeCompleted(AsShared());
	}
}

FString FControlFlowNode::GetNodeName() const
{
	return NodeName;
}

void FControlFlowNode::LogExecution()
{
	if (Parent.IsValid())
	{
		Parent.Pin()->LogNodeExecution(*this);
	}
}

FControlFlowNode_RequiresCallback::FControlFlowNode_RequiresCallback(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName)
	: FControlFlowNode(ControlFlowParent, FlowNodeDebugName)
{
}

FControlFlowNode_RequiresCallback::FControlFlowNode_RequiresCallback(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName, const TDelegate<void (TSharedRef<FControlFlowNode>)>& InCallback)
	: FControlFlowNode(ControlFlowParent, FlowNodeDebugName)
	, Process(InCallback)
{
}

void FControlFlowNode_RequiresCallback::Execute()
{
	LogExecution();

	if (Process.IsBound())
	{
		if (Parent.IsValid())
		{
			UE_LOG(LogControlFlows, Verbose, TEXT("ControlFlow - Executing %s.%s -  Waiting On Callback"), *(Parent.Pin()->GetFlowPath().Append(Parent.Pin()->DebugName)), *NodeName);
		}

		Process.Execute(AsShared());
	}
	else
	{
		ContinueFlow();
	}
}

FControlFlowNode_SelfCompleting::FControlFlowNode_SelfCompleting(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName)
	: FControlFlowNode(ControlFlowParent, FlowNodeDebugName)
{
}

FControlFlowNode_SelfCompleting::FControlFlowNode_SelfCompleting(TSharedRef<FControlFlow> ControlFlowParent, const FString& FlowNodeDebugName, const TDelegate<void (void)>& InCallback)
	: FControlFlowNode(ControlFlowParent, FlowNodeDebugName)
	, Process(InCallback)
{
}

void FControlFlowNode_SelfCompleting::Execute()
{
	LogExecution();

	if (Parent.IsValid())
	{
		Parent.Pin()->ExecuteNode(SharedThis(this));
	}
}

FControlFlowNode_Task::FControlFlowNode_Task(TSharedRef<FControlFlow> ControlFlowParent, TSharedRef<FControlFlowSubTaskBase> Module, const FString& FlowNodeDebugName)
	: FControlFlowNode(ControlFlowParent, FlowNodeDebugName)
	, FlowTask(Module)
{
}

void FControlFlowNode_Task::CancelFlow()
{
	bCancelled = true;
	OnCancelRequestedDelegate.ExecuteIfBound(SharedThis(this));
}

void FControlFlowNode_Task::CompleteCancelFlow()
{
	FControlFlowNode::CancelFlow();
}

void FControlFlowNode_Task::Execute()
{
	LogExecution();

	if (OnExecuteDelegate.IsBound())
	{
		OnExecuteDelegate.Execute(SharedThis(this));
	}
	else
	{
		ContinueFlow();
	}
}

FString FControlFlowNode_Task::GetNodeName() const
{
	return NodeName + TEXT("(") + FlowTask->DebugName + TEXT(")");
}
