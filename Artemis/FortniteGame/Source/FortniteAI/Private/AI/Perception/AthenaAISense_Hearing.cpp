#include "pch.h"
#include "../../../Public/AI/Perception/AthenaAISense_Hearing.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIDirector.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\AthenaAISettings.h"

float AthenaAISense_Hearing::Update(UAthenaAISense_Hearing* __this)
{
	UAIPerceptionSystem* PerceptionSystem = __this->PerceptionSystemInstance;
	AAthenaAIDirector* AIDirector = Cast<AAthenaAIDirector>(FortAIDirector::GetCurrent(__this->GetWorld()));
	if (!PerceptionSystem || !AIDirector)
	{
		return Originals::Update(__this);
	}

	const bool bHasBots = AIDirector->PlayerBotPawns.Num() + AIDirector->NonPlayerBotPawns.Num() > 0;
	const float SpeedOfSoundSqScalar = __this->SpeedOfSoundSq > 0.0f ? 1.0f / __this->SpeedOfSoundSq : 0.0f;

	for (const FAINoiseEvent& NoiseEvent : __this->NoiseEvents)
	{
		const float Loudness = FMath::Max(NoiseEvent.Loudness, 0.0f);
		const float NPCHearingRange = AthenaAISettings::MaxNPCHearingRangeStatic * Loudness;
		const float BotHearingRange = NoiseEvent.MaxRange > 0.0f ? NoiseEvent.MaxRange : AthenaAISettings::MaxBotHearingRangeStatic;
		const AController* InstigatorController = NoiseEvent.Instigator ? NoiseEvent.Instigator->GetInstigatorController() : nullptr;

		for (auto& ListenerPair : PerceptionSystem->AllListeners)
		{
			const FPerceptionListener& Listener = ListenerPair.Value();
			if (!(Listener.Filter & (1u << __this->SenseID)))
			{
				continue;
			}

			const UAIPerceptionComponent* PerceptionComponent = Listener.Listener.Get();
			const AAIController* ListenerController = PerceptionComponent ? PerceptionComponent->AIOwner : nullptr;
			const FDigestedHearingProperties* DigestedProperties = __this->DigestedProperties.Find(ListenerPair.Key());
			if (!ListenerController || !DigestedProperties || ListenerController == InstigatorController)
			{
				continue;
			}

			const float DistSq = FVector::DistSquared(Listener.CachedLocation, NoiseEvent.NoiseLocation);
			const APlayerState* PlayerState = ListenerController->PlayerState;
			if (bHasBots && PlayerState && PlayerState->bIsABot)
			{
				if (DistSq > FMath::Square(BotHearingRange) || DistSq > DigestedProperties->HearingRangeSq)
				{
					continue;
				}
			}
			else if (DistSq > FMath::Square(NPCHearingRange))
			{
				continue;
			}

			if (!FAISenseAffiliationFilter::ShouldSenseTeam(Listener.TeamIdentifier, NoiseEvent.TeamIdentifier, DigestedProperties->AffiliationFlags))
			{
				continue;
			}

			const FAIStimulus Stimulus = FAIStimulus::Create(__this, Loudness, NoiseEvent.NoiseLocation, Listener.CachedLocation, 0, NoiseEvent.Tag);
			PerceptionSystem->RegisterDelayedStimulus(ListenerPair.Key(), FMath::Sqrt(DistSq * SpeedOfSoundSqScalar), NoiseEvent.Instigator, Stimulus);
		}
	}

	return Originals::Update(__this);
}

void AthenaAISense_Hearing::LoadModule()
{
	FMemoryLibrary::VFTHook(UAthenaAISense_Hearing::GetDefaultObj()->VTable, 0x5E, Update, Originals::Update);
}