#pragma once
#include "CoreMinimal.h"

class AIGoalComponent
{
private:
	class Originals
	{
	public:
		static inline void (*EndPlay)(UAIGoalComponent* __this, EEndPlayReason EndPlayReason);
	};
public:
	static void RegisterForGoalDetection(UAIGoalComponent* __this);
	static void UnregisterForGoalDetection(UAIGoalComponent* __this);
	static void EndPlay(UAIGoalComponent* __this, EEndPlayReason EndPlayReason);
	static void LoadModule();
};