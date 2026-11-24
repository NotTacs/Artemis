#include "pch.h"
#include "../../Public/Athena/FortPlayerPawnAthena.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortPlayerPawnAthena::PreReplication(AFortPlayerPawnAthena* __this, void* ChangedPropertyTracker)
{
	Originals::PreReplication(__this, ChangedPropertyTracker);

	/* SO SCUFFED*/

	UAbilitySystemComponent* AbilitySystemComponent = __this->AbilitySystemComponent;
	if (!AbilitySystemComponent || !__this->HasAuthority())
	{
		return;
	}

	__this->SimulatedProxyActiveGameplayCues.PreReplication(AbilitySystemComponent->ActiveGameplayCues);
	__this->SimulatedProxyMinimalReplicationGameplayCues.PreReplication(AbilitySystemComponent->MinimalReplicationGameplayCues);
}

void FortPlayerPawnAthena::LoadModule()
{
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x61, PreReplication, Originals::PreReplication);
}