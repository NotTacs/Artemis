#pragma once
#include "CoreMinimal.h"

class FortAbilityTask_PlayMontageWaitTarget
{
private:
	class Originals
	{
	public:
		static inline void (*Activate)(UFortAbilityTask_PlayMontageWaitTarget* __this);
		static inline void (*OnTargetDataReadyCallback)(UFortAbilityTask_PlayMontageWaitTarget* __this, const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag);
	};
public:
	static void OnTargetDataReadyCallback(UFortAbilityTask_PlayMontageWaitTarget* __this, const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag);
	static void TriggerServerSimulation(UFortAbilityTask_PlayMontageWaitTarget* __this);
	static void PrepareTriggerTimer(UFortAbilityTask_PlayMontageWaitTarget* __this);
	static void Activate(UFortAbilityTask_PlayMontageWaitTarget* __this);
	static void LoadModule();
};