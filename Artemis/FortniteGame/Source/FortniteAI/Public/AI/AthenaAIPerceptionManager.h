#pragma once
#include "CoreMinimal.h"

class AthenaAIPerceptionManager
{
public:
	static void OnAISettingsUpdated(UAthenaAIPerceptionManager* __this, const UAthenaAISettings* NewAISettings);
};