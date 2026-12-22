#pragma once
#include "CoreMinimal.h"

class FortAthenaBTTask_Interact
{
public:
	static void OnTaskFinished(UFortAthenaBTTask_Interact* __this, UBehaviorTreeComponent* OwnerComp, FBTInteractTaskMemory* NodeMemory, EBTNodeResult TaskResult);
	static void LoadModule();
};
