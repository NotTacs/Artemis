#include "pch.h"
#include "../../Public/Athena/FortPlayerPawnAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortPlayerPawnAthena::PreReplication(AFortPlayerPawnAthena* __this, void* ChangedPropertyTracker)
{
	Originals::PreReplication(__this, ChangedPropertyTracker);

	/* Actually mabye not scuffed*/

	if (!__this->HasAuthority())
	{
		return;
	}

	UAbilitySystemComponent* AbilitySystemComponent = __this->AbilitySystemComponent;
	if (!AbilitySystemComponent || !AbilitySystemComponent->IsA(UFortAbilitySystemComponent::StaticClass()))
	{
		return;
	}

	__this->SimulatedProxyActiveGameplayCues.PreReplication(AbilitySystemComponent->ActiveGameplayCues);
	__this->SimulatedProxyMinimalReplicationGameplayCues.PreReplication(AbilitySystemComponent->MinimalReplicationGameplayCues);

	const FMinimalReplicationTagCountMap& SourceTags = AbilitySystemComponent->MinimalReplicationTags;
	__this->FastReplicationMinimalReplicationTags.TagMap = SourceTags.TagMap;
	__this->FastReplicationMinimalReplicationTags.MapID = SourceTags.MapID;
}

void FortPlayerPawnAthena::SetIsInsideSafeZone(AFortPlayerPawn* __this, const bool bNewValue)
{
	if (__this->GetLocalRole() == ENetRole::ROLE_Authority && __this->bIsInsideSafeZone != bNewValue)
	{
		__this->bIsInsideSafeZone = bNewValue;
		__this->OnRep_IsInsideSafeZone();
	}
}

void FortPlayerPawnAthena::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x61, PreReplication, Originals::PreReplication);
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x23E, SetIsInsideSafeZone);
}