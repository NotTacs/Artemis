#include "pch.h"
#include "../../Public/AI/AthenaAIPerceptionManager.h"

void AthenaAIPerceptionManager::OnAISettingsUpdated(UAthenaAIPerceptionManager* __this, const UAthenaAISettings* NewAISettings)
{
	if (!__this->GetWorld())
	{
		return;
	}

	__this->MaxPlayerSpeedScaleFootstepSounds = FMath::Max(NewAISettings->MaxPlayerSpeedScaleFootstepSounds, 0.001f);
	__this->MinFootstepHearingRange = FMath::Max(NewAISettings->MinFootstepHearingRange, 0.0f);
	__this->MaxFootstepHearingRange = FMath::Max(__this->MinFootstepHearingRange, NewAISettings->MaxFootstepHearingRange);
	__this->CrouchHearingModifier = FMath::Min(NewAISettings->CrouchHearingModifier, 1.0f);
}