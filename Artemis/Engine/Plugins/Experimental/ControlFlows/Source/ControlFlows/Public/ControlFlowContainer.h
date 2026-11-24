#pragma once
#include "CoreMinimal.h"
#include "ControlFlow.h"

class FControlFlowContainerBase : public TSharedFromThis<FControlFlowContainerBase>
{
public:
	FControlFlowContainerBase(TSharedRef<FControlFlow> InFlow, const FString& FlowId);
	virtual ~FControlFlowContainerBase() {}

	virtual const void* GetOwningObject() const = 0;

	bool OwningObjectIsValid() const { return GetOwningObject() != nullptr; }
	TSharedRef<FControlFlow> GetControlFlow() const { return ControlFlow; }
	const FString& GetFlowName() const { return FlowName; }

private:
	TSharedRef<FControlFlow> ControlFlow;
	FString FlowName;
};

template<typename OwningObjectT, bool bIsUObject = std::is_base_of_v<UObject, OwningObjectT>>
class FControlFlowContainerInternal;

template<typename OwningObjectT>
class FControlFlowContainerInternal<OwningObjectT, true> : public FControlFlowContainerBase
{
public:
	FControlFlowContainerInternal(OwningObjectT* InOwner, TSharedRef<FControlFlow> InFlow, const FString& FlowId)
		: FControlFlowContainerBase(InFlow, FlowId)
	{
		OwningObject = const_cast<std::remove_cv_t<OwningObjectT>*>(InOwner);
	}

	virtual const void* GetOwningObject() const override { return OwningObject.Get(); }

private:
	TWeakObjectPtr<std::remove_cv_t<OwningObjectT>> OwningObject;
};

template<typename OwningObjectT>
class FControlFlowContainerInternal<OwningObjectT, false> : public FControlFlowContainerBase
{
public:
	FControlFlowContainerInternal(OwningObjectT* InOwner, TSharedRef<FControlFlow> InFlow, const FString& FlowId)
		: FControlFlowContainerBase(InFlow, FlowId)
		, OwningObject(InOwner)
	{
	}

	virtual const void* GetOwningObject() const override { return OwningObject; }

private:
	const OwningObjectT* OwningObject;
};

template<typename OwningObjectT>
class TControlFlowContainer final : public FControlFlowContainerInternal<OwningObjectT>
{
public:
	TControlFlowContainer(OwningObjectT* InOwner, TSharedRef<FControlFlow> InFlow, const FString& FlowId)
		: FControlFlowContainerInternal<OwningObjectT>(InOwner, InFlow, FlowId)
	{
	}
};
