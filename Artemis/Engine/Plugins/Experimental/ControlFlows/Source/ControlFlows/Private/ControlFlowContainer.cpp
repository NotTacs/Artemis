#include "pch.h"
#include "../Public/ControlFlowManager.h"

FControlFlowContainerBase::FControlFlowContainerBase(TSharedRef<FControlFlow> InFlow, const FString& FlowId)
	: ControlFlow(InFlow)
	, FlowName(FlowId)
{
}
