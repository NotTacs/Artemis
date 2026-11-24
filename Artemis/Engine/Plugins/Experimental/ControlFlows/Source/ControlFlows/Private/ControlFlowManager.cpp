#include "pch.h"
#include "../Public/ControlFlowManager.h"

void FControlFlowStatics::HandleControlFlowStartedNotification(TSharedRef<const FControlFlow> InFlow)
{
	static void (*FControlFlowStatics__HandleControlFlowStartedNotification)(TSharedRef<const FControlFlow> InFlow) = decltype(FControlFlowStatics__HandleControlFlowStartedNotification)(InSDKUtils::GetImageBase() + 0x1B01BE8);
	FControlFlowStatics__HandleControlFlowStartedNotification(InFlow);
}

void FControlFlowStatics::CheckForInvalidFlows()
{
	static void (*FControlFlowStatics__CheckForInvalidFlows)() = decltype(FControlFlowStatics__CheckForInvalidFlows)(InSDKUtils::GetImageBase() + 0x1B02234);
	FControlFlowStatics__CheckForInvalidFlows();
}

void FControlFlowStatics::CheckNewlyCreatedFlows()
{
	static void (*FControlFlowStatics__CheckNewlyCreatedFlows)() = decltype(FControlFlowStatics__CheckNewlyCreatedFlows)(InSDKUtils::GetImageBase() + 0x1B02D10);
	FControlFlowStatics__CheckNewlyCreatedFlows();
}

TArray<TSharedRef<FControlFlowContainerBase>>& FControlFlowStatics::GetNewlyCreatedFlows()
{
	return *reinterpret_cast<TArray<TSharedRef<FControlFlowContainerBase>>*>(InSDKUtils::GetImageBase() + 0xB4E0B20);
}

TArray<TSharedRef<FControlFlowContainerBase>>& FControlFlowStatics::GetPersistentFlows()
{
	return *reinterpret_cast<TArray<TSharedRef<FControlFlowContainerBase>>*>(InSDKUtils::GetImageBase() + 0xB4E0B30);
}

TArray<TSharedRef<FControlFlowContainerBase>>& FControlFlowStatics::GetExecutingFlows()
{
	return *reinterpret_cast<TArray<TSharedRef<FControlFlowContainerBase>>*>(InSDKUtils::GetImageBase() + 0xB4E0B40);
}

TArray<TSharedRef<FControlFlowContainerBase>>& FControlFlowStatics::GetFinishedFlows()
{
	return *reinterpret_cast<TArray<TSharedRef<FControlFlowContainerBase>>*>(InSDKUtils::GetImageBase() + 0xB4E0B50);
}
