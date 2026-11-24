#pragma once
#include "CoreMinimal.h"

class FControlFlowNode;
class FControlFlowNode_SelfCompleting;
class FControlFlowNode_RequiresCallback;
class FControlFlowNode_Task;
class FControlFlowSubTaskBase;
class FControlFlowSimpleSubTask;
class FControlFlowTask_Loop;
class FControlFlowTask_Branch;
class FControlFlowTask_BranchLegacy;
class FControlFlowTask_ConcurrentFlows;
class FControlFlowBranch;
class FConcurrentControlFlows;
class FControlFlowStatics;

DECLARE_LOG_CATEGORY_EXTERN(LogControlFlows, Log, All);

struct FControlFlow : public TSharedFromThis<FControlFlow>
{
	friend class FControlFlowNode;
	friend class FControlFlowNode_RequiresCallback;
	friend class FControlFlowNode_SelfCompleting;

public:
	TDelegate<void (void)> OnCompleteDelegate;
	TDelegate<void (void)> OnExecutedWithoutAnyNodesDelegate;
	TDelegate<void (void)> OnCancelledDelegate;
	FString DebugName;
	int32 UnnamedNodeCounter;
	TSharedPtr<FControlFlowNode_Task> CurrentlyRunningTask;
	TSharedPtr<FControlFlowNode> CurrentNode;
	TArray<TSharedRef<FControlFlow>> SubFlowStack_ForDebugging;
	TArray<TSharedRef<FControlFlowNode>> FlowQueue;

public:
	FControlFlow(const FString& FlowDebugName = TEXT(""));

	void CancelFlow();
	void ExecuteFlow();
	TOptional<FString> GetCurrentStepDebugName() const;
	TSharedRef<FControlFlowTask_BranchLegacy> QueueBranch(TDelegate<int32 (void)>& BranchDecider, const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FConcurrentControlFlows>)>& QueueConcurrentFlows(const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlow>)>& QueueControlFlow(const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<int32 (TSharedRef<FControlFlowBranch>)>& QueueControlFlowBranch(const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (void)>& QueueFunction(const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlow>)>& QueueLoop(TDelegate<bool (void)>& LoopCompleteDelgate, const FString& TaskName = TEXT(""), const FString& FlowNodeDebugName = TEXT(""));
	TDelegate<void (TSharedRef<FControlFlowNode>)>& QueueWait(const FString& FlowNodeDebugName = TEXT(""));
	void Reset();

	TDelegate<void (void)>& OnComplete() { return OnCompleteDelegate; }
	TDelegate<void (void)>& OnExecutedWithoutAnyNodes() { return OnExecutedWithoutAnyNodesDelegate; }
	TDelegate<void (void)>& OnCancelled() { return OnCancelledDelegate; }
	bool IsRunning() const { return CurrentNode.IsValid(); }
	int32 NumInQueue() const { return FlowQueue.Num(); }
	const FString& GetDebugName() const { return DebugName; }

	template<typename... ArgsT> FControlFlow& QueueStep(const TCHAR* NodeName, ArgsT... Params);
	template<typename... ArgsT> FControlFlow& QueueStep(ArgsT... Params);
	template<typename BranchLambdaT> FControlFlow& BranchFlow(BranchLambdaT InBranchLambda);

private:
	void ExecuteNextNodeInQueue();
	void ExecuteNode(TSharedRef<FControlFlowNode_SelfCompleting> SelfCompletingNode);
	FString FormatOrGetNewNodeDebugName(const FString& FlowNodeDebugName = TEXT(""));
	FString GetFlowPath() const;
	int32 GetRepeatedFlowCount() const;
	void HandleControlFlowNodeCompleted(TSharedRef<const FControlFlowNode> NodeCompleted);
	void HandleOnTaskCancelled();
	void HandleOnTaskComplete();
	void HandleTaskNodeCancelled(TSharedRef<FControlFlowNode_Task> TaskNode);
	void HandleTaskNodeExecuted(TSharedRef<FControlFlowNode_Task> TaskNode);
	void LogNodeExecution(const FControlFlowNode& NodeExecuted);

	template<typename BindingObjectT, typename... ArgsT> void QueueStep_Internal(const FString& InDebugName, BindingObjectT* InBindingObject, ArgsT... Params);
	template<typename BindingObjectT, typename... ArgsT> void QueueStep_Internal(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, ArgsT... Params);
	template<typename BindingObjectT, typename... ArgsT> void QueueStep_Internal_DeduceBindingObject(const FString& InDebugName, BindingObjectT* InBindingObject, ArgsT... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlowNode>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlow>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FConcurrentControlFlows>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlowNode>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params);
	template<typename BindingObjectT, typename... PayloadTypes> void QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlow>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params);

	static int32 UnnamedControlFlowCounter;
};

static_assert(sizeof(FControlFlow) == 0x98, "FControlFlow must match the 19.10 layout");

template<typename... ArgsT>
FControlFlow& FControlFlow::QueueStep(const TCHAR* NodeName, ArgsT... Params)
{
	QueueStep_Internal(FormatOrGetNewNodeDebugName(NodeName), Params...);
	return *this;
}

template<typename... ArgsT>
FControlFlow& FControlFlow::QueueStep(ArgsT... Params)
{
	QueueStep_Internal(FormatOrGetNewNodeDebugName(), Params...);
	return *this;
}

template<typename BranchLambdaT>
FControlFlow& FControlFlow::BranchFlow(BranchLambdaT InBranchLambda)
{
	QueueControlFlowBranch(FormatOrGetNewNodeDebugName()).BindLambda(InBranchLambda);
	return *this;
}

template<typename BindingObjectT, typename... ArgsT>
void FControlFlow::QueueStep_Internal(const FString& InDebugName, BindingObjectT* InBindingObject, ArgsT... Params)
{
	QueueStep_Internal_DeduceBindingObject(InDebugName, InBindingObject, Params...);
}

template<typename BindingObjectT, typename... ArgsT>
void FControlFlow::QueueStep_Internal(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, ArgsT... Params)
{
	QueueStep_Internal_TSharedFromThis(InDebugName, InBindingObject, Params...);
}

template<typename BindingObjectT, typename... ArgsT>
void FControlFlow::QueueStep_Internal_DeduceBindingObject(const FString& InDebugName, BindingObjectT* InBindingObject, ArgsT... Params)
{
	if constexpr (std::is_base_of_v<UObject, BindingObjectT>)
	{
		QueueStep_Internal_UObject(InDebugName, InBindingObject, Params...);
	}
	else
	{
		QueueStep_Internal_TSharedFromThis(InDebugName, StaticCastSharedRef<BindingObjectT>(InBindingObject->AsShared()), Params...);
	}
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueFunction(InDebugName).BindUObject(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlowNode>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueWait(InDebugName).BindUObject(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlow>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueControlFlow(InDebugName).BindUObject(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_UObject(const FString& InDebugName, BindingObjectT* InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FConcurrentControlFlows>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueConcurrentFlows(InDebugName).BindUObject(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueFunction(InDebugName).BindSP(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlowNode>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueWait(InDebugName).BindSP(InBindingObject, InFunction, Params...);
}

template<typename BindingObjectT, typename... PayloadTypes>
void FControlFlow::QueueStep_Internal_TSharedFromThis(const FString& InDebugName, TSharedRef<BindingObjectT> InBindingObject, typename TMemFunPtrType<false, BindingObjectT, void (TSharedRef<FControlFlow>, PayloadTypes...)>::Type InFunction, PayloadTypes... Params)
{
	QueueControlFlow(InDebugName).BindSP(InBindingObject, InFunction, Params...);
}
