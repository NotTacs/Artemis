#include "pch.h"
#include "../../../Public/Abilities/Tasks/FortAbilityTask_PlayMontageWaitTarget.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAbilityTask_PlayMontageWaitTarget::OnTargetDataReadyCallback(UFortAbilityTask_PlayMontageWaitTarget* __this, const FGameplayAbilityTargetDataHandle& Data, FGameplayTag ApplicationTag)
{
	if (__this->TargetDataPolicy == EFortAbilityTargetDataPolicy::SimulateOnServer && !__this->bReceivedDataFromClient)
	{
		if (UFortGameplayAbility* FortAbility = Cast<UFortGameplayAbility>(__this->Ability))
		{
			if (UAbilitySystemComponent* ASC = __this->AbilitySystemComponent)
			{
				ASC->ConsumeClientReplicatedTargetData(FortAbility->CurrentSpecHandle, FortAbility->CurrentActivationInfo.PredictionKeyWhenActivated);
				return;
			}
		}
	}

	Originals::OnTargetDataReadyCallback(__this, Data, ApplicationTag);
}

void FortAbilityTask_PlayMontageWaitTarget::TriggerServerSimulation(UFortAbilityTask_PlayMontageWaitTarget* __this)
{
	if (!__this->bIsWaitingForServerSimulation || __this->bReceivedDataFromClient)
	{
		return;
	}

	__this->bIsWaitingForServerSimulation = false;

	UFortGameplayAbility* FortAbility = Cast<UFortGameplayAbility>(__this->Ability);
	UFortAbilitySystemComponent* FortASC = Cast<UFortAbilitySystemComponent>(__this->AbilitySystemComponent);
	if (__this->TaskState != EGameplayTaskState::Active || !FortAbility || !FortASC || !FortAbility->bIsActive || !__this->MontageInfo.MontageToPlay)
	{
		return;
	}

	for (const FAnimNotifyEvent& NotifyEvent : __this->MontageInfo.MontageToPlay->Notifies)
	{
		const UFortAnimNotify_TriggerGameplayAbility* TriggerNotify = Cast<UFortAnimNotify_TriggerGameplayAbility>(NotifyEvent.Notify);
		if (!TriggerNotify || NotifyEvent.GetTriggerTime() != __this->ServerSimulationTime)
		{
			continue;
		}

		Originals::OnTargetDataReadyCallback(__this, FGameplayAbilityTargetDataHandle(), FGameplayTag());
		return;
	}
}

void FortAbilityTask_PlayMontageWaitTarget::PrepareTriggerTimer(UFortAbilityTask_PlayMontageWaitTarget* __this)
{
	FTimerManager* TimerManager = FTimerManager::Get(__this);
	if (!TimerManager || !__this->MontageInfo.MontageToPlay)
	{
		return;
	}

	bool bFoundTrigger = false;
	__this->ServerSimulationTime = 0.0f;
	for (const FAnimNotifyEvent& NotifyEvent : __this->MontageInfo.MontageToPlay->Notifies)
	{
		if (NotifyEvent.Notify && !NotifyEvent.NotifyStateClass && NotifyEvent.Notify->IsA<UFortAnimNotify_TriggerGameplayAbility>())
		{
			bFoundTrigger = true;
			__this->ServerSimulationTime = NotifyEvent.GetTriggerTime();
			break;
		}
	}


	if (!bFoundTrigger)
	{
		return;
	}

	const float PlayRate = __this->MontageInfo.AnimPlayRate > 0.0f ? __this->MontageInfo.AnimPlayRate : 1.0f;
	const float TriggerDelay = FMath::Max((__this->ServerSimulationTime / PlayRate) + __this->ServerSimulationDelay, KINDA_SMALL_NUMBER);

	__this->bIsWaitingForServerSimulation = true;
	__this->bReceivedDataFromClient = false;

	FTimerHandle TriggerTimerHandle;
	TimerManager->SetTimer(TriggerTimerHandle, FTimerDelegate::CreateWeakLambda(__this, [__this]()
	{
		TriggerServerSimulation(__this);
	}), TriggerDelay, false);
}

void FortAbilityTask_PlayMontageWaitTarget::Activate(UFortAbilityTask_PlayMontageWaitTarget* __this)
{
	Originals::Activate(__this);

	if (__this->TargetDataPolicy != EFortAbilityTargetDataPolicy::SimulateOnServer)
	{
		return;
	}

	UFortGameplayAbility* FortAbility = Cast<UFortGameplayAbility>(__this->Ability);
	UFortAbilitySystemComponent* FortASC = Cast<UFortAbilitySystemComponent>(__this->AbilitySystemComponent);

	if (!FortAbility || !FortASC || !FortAbility->CurrentActorInfo)
	{
		return;
	}

	const FGameplayAbilitySpecHandle SpecHandle = FortAbility->CurrentSpecHandle;
	const FPredictionKey ActivationPredictionKey = FortAbility->CurrentActivationInfo.PredictionKeyWhenActivated;
	AActor* OwnerActor = FortAbility->CurrentActorInfo->OwnerActor.Get(true);
	const bool bIsNetAuthority = OwnerActor && OwnerActor->GetLocalRole() == ENetRole::ROLE_Authority;

	AFortPawn* ActivatingPawn = FortAbility->GetActivatingPawn();
	if (bIsNetAuthority && ActivatingPawn && !ActivatingPawn->IsBotControlled())
	{
		PrepareTriggerTimer(__this);
	}
}

void FortAbilityTask_PlayMontageWaitTarget::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5c7fa84, Activate, Originals::Activate);
	FMemoryLibrary::DetourHook(0x5c908f8, OnTargetDataReadyCallback, Originals::OnTargetDataReadyCallback);
}