#include "pch.h"
#include "../../../../Public/Athena/AI/Systems/AthenaAIServiceLoot.h"
#include "Engine/Source/Runtime/Engine/Public/TimerManager.h"

void AthenaAIServiceLoot::UnregisterChestLoot(UAthenaAIServiceLoot* __this, ABuildingContainer* LootActor)
{
	if (FMath::FRand() < __this->RemoveInvalidChestFromOctreeProbability.GetValueAtLevel(0.0f))
	{
		__this->LootOctree.RemoveLootActor(LootActor);
	}
	else
	{
		__this->LootOctree.SetLootElementState(LootActor, 1);
	}
}

void AthenaAIServiceLoot::RegisterChestLoot(UAthenaAIServiceLoot* __this, ABuildingContainer* LootActor, const ELootElementState State)
{
    if (__this->LootOctree.GetObjectOctTreeID(LootActor->GetUniqueId()))
    {
        return;
    }

    if (__this->BotBuildingContainerBlacklistDataTable)
    {
        const UClass* LootActorClass = LootActor->Class;

        for (TMap<FName, uint8*>::TConstIterator RowItr = __this->BotBuildingContainerBlacklistDataTable->GetRowMap().CreateConstIterator(); RowItr; ++RowItr)
        {
            FFortBotBuildingContainerBlacklistDataTableRow* Data = reinterpret_cast<FFortBotBuildingContainerBlacklistDataTableRow*>(RowItr.Value());
            if (Data->bIsBlacklisted && LootActorClass->IsSubclassOf(Data->BlacklistedActorClass))
            {
                return;
            }
        }
    }

    if (State == ELootElementState::Unavailable)
    {
        const float Roll = FMath::FRand();
        if (Roll <= __this->RemoveInvalidChestFromOctreeProbability.GetValueAtLevel(0))
        {
            return;
        }
    }

    __this->LootOctree.AddLootActor(LootActor, ELootElementType::Chest, State);
}

void AthenaAIServiceLoot::RegisterSupplyDrop(UAthenaAIServiceLoot* __this, AFortAthenaSupplyDrop* SupplyDrop)
{
    if (SupplyDrop && __this->CachedGameMode)
    {
        FCachedSupplyDrop& CachedSupplyDrop = __this->CachedSupplyDrops.AddDefaulted_GetRef();
        CachedSupplyDrop.supplydrop = SupplyDrop;
        CachedSupplyDrop.LastLocation = SupplyDrop->GetActorLocation();

        if (UWorld* World = __this->CachedGameMode->GetWorld())
        {
            if (!FTimerManager::Get(World)->IsTimerActive(__this->UpdateSupplyDropTimer))
            {
                FTimerManager::Get(World)->SetTimer(__this->UpdateSupplyDropTimer, FTimerDelegate::CreateUObject(__this, &UAthenaAIServiceLoot::UpdateSupplyDropStatus), __this->SupplyDropStatusUpdateRate.GetValueAtLevel(0), true);
            }
        }
    }
}

void AthenaAIServiceLoot::UnregisterSupplyDrop(UAthenaAIServiceLoot* __this, AFortAthenaSupplyDrop* SupplyDrop)
{
    if (!__this->CachedGameMode)
    {
        return;
    }

    for (int32 Index = 0; Index < __this->CachedSupplyDrops.Num(); ++Index)
    {
        const FCachedSupplyDrop CachedSupplyDrop = __this->CachedSupplyDrops[Index];
        if (CachedSupplyDrop.supplydrop == SupplyDrop)
        {
            if (CachedSupplyDrop.bInOctree)
            {
                __this->LootOctree.RemoveLootActor(SupplyDrop);
            }

            __this->CachedSupplyDrops.RemoveAtSwap(Index);
            break;
        }
    }

    if (__this->CachedSupplyDrops.Num() == 0)
    {
        if (UWorld* World = __this->CachedGameMode->GetWorld())
        {
            if (FTimerManager::Get(World)->IsTimerActive(__this->UpdateSupplyDropTimer))
            {
                FTimerManager::Get(World)->ClearTimer(__this->UpdateSupplyDropTimer);
            }
        }
    }
}
