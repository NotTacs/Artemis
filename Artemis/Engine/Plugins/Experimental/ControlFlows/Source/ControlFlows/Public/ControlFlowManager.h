#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"
#include "ControlFlowNode.h"
#include "ControlFlowTask.h"
#include "ControlFlowBranch.h"
#include "ControlFlowConcurrency.h"
#include "ControlFlowContainer.h"

class FControlFlowStatics
{
	friend struct FControlFlow;

public:
	template<typename OwningObjectT>
	static FControlFlow& Create(OwningObjectT* OwningObject, const FString& FlowId)
	{
		ensureAlways(FlowId.Len() > 0);

		if (FControlFlow* FoundFlow = Find(OwningObject, FlowId))
		{
			ensureAlways(false);
			FoundFlow->Reset();
			return *FoundFlow;
		}

		return Create_Internal(OwningObject, FlowId, false);
	}

	template<typename OwningObjectT>
	static FControlFlow& CreatePersistent(OwningObjectT* OwningObject, const FString& FlowId)
	{
		ensureAlways(FlowId.Len() > 0);

		if (FControlFlow* FoundFlow = Find(OwningObject, FlowId))
		{
			ensureAlways(false);
			FoundFlow->Reset();
			return *FoundFlow;
		}

		return Create_Internal(OwningObject, FlowId, true);
	}

	template<typename OwningObjectT>
	static FControlFlow* Find(OwningObjectT* OwningObject, const FString& FlowId)
	{
		TSharedPtr<FControlFlow> FoundFlow = Find_Internal(OwningObject, FlowId, GetNewlyCreatedFlows());

		if (!FoundFlow.IsValid())
		{
			FoundFlow = Find_Internal(OwningObject, FlowId, GetExecutingFlows());
		}

		if (!FoundFlow.IsValid())
		{
			FoundFlow = Find_Internal(OwningObject, FlowId, GetFinishedFlows());
		}

		if (!FoundFlow.IsValid())
		{
			FoundFlow = Find_Internal(OwningObject, FlowId, GetPersistentFlows());
		}

		return FoundFlow.Get();
	}

private:
	template<typename OwningObjectT>
	static FControlFlow& Create_Internal(OwningObjectT* OwningObject, const FString& FlowId, bool bIsPersistent)
	{
		check(OwningObject);

		TSharedRef<FControlFlow> NewFlow = MakeShared<FControlFlow>(FlowId);
		TSharedRef<TControlFlowContainer<OwningObjectT>> NewContainer = MakeShared<TControlFlowContainer<OwningObjectT>>(OwningObject, NewFlow, FlowId);

		if (bIsPersistent)
		{
			GetPersistentFlows().Add(NewContainer);
		}
		else
		{
			GetNewlyCreatedFlows().Add(NewContainer);
		}

		NewContainer->GetControlFlow()->Reset();

		CheckNewlyCreatedFlows();

		return NewContainer->GetControlFlow().Get();
	}

	template<typename OwningObjectT>
	static TSharedPtr<FControlFlow> Find_Internal(OwningObjectT* OwningObject, const FString& FlowId, TArray<TSharedRef<FControlFlowContainerBase>>& InArray)
	{
		if (OwningObject)
		{
			for (const TSharedRef<FControlFlowContainerBase>& ControlFlowContainer : InArray)
			{
				if (ControlFlowContainer->OwningObjectIsValid() && ControlFlowContainer->GetOwningObject() == OwningObject && ControlFlowContainer->GetFlowName().Equals(FlowId, ESearchCase::IgnoreCase))
				{
					return ControlFlowContainer->GetControlFlow();
				}
			}
		}

		return nullptr;
	}

	static void HandleControlFlowStartedNotification(TSharedRef<const FControlFlow> InFlow);
	static void CheckForInvalidFlows();
	static void CheckNewlyCreatedFlows();

	static TArray<TSharedRef<FControlFlowContainerBase>>& GetNewlyCreatedFlows();
	static TArray<TSharedRef<FControlFlowContainerBase>>& GetPersistentFlows();
	static TArray<TSharedRef<FControlFlowContainerBase>>& GetExecutingFlows();
	static TArray<TSharedRef<FControlFlowContainerBase>>& GetFinishedFlows();
};
