#include "pch.h"
#include "../../Public/Pawns/FortPlayerPawn.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIGoalManager.h"

void FortPlayerPawn::PossessedBy(AFortPlayerPawn* __this, AController* NewController)
{
	Originals::PossessedBy(__this, NewController);

	if (__this->Mesh)
	{
		__this->Mesh->bOnlyAllowAutonomousTickPose = false;
	}

	if (AFortAIGoalManager* AIGoalManager = FortAIGoalManager::GetCurrent(__this->GetWorld()))
	{
		FortAIGoalManager::NotifyOfNewPlayer(AIGoalManager, __this);
	}
}

void FortPlayerPawn::ServerHoistDBNOPlayer_Implementation(AFortPlayerPawn* __this, AFortPlayerPawn* InDBNOHoistee)
{
	UE_LOG(LogFort, Log, TEXT("Hoising %s, Owner: %s"), *InDBNOHoistee->GetName(), *__this->GetName());
	if (!InDBNOHoistee || InDBNOHoistee == __this || !__this->Controller || __this->bIsDBNO)
	{
		return;
	}

	if (!InDBNOHoistee->CanCarryDBNO(__this->Controller))
	{
		return;
	}

	InDBNOHoistee->HoistDBNOPlayer(__this, EFortDBNOCarryEvent::PickedUp);
}


void FortPlayerPawn::SetHeldObject(AFortPlayerPawn* __this, AActor* InHeldObject)
{
	__this->HeldObject = InHeldObject;

	if (AFortPlayerController* PlayerController = Cast<AFortPlayerController>(__this->Controller))
	{
		PlayerController->bHoldingObject = __this->HeldObject.Get() != nullptr;
	}
}

void FortPlayerPawn::LoadModule()
{
	FMemoryLibrary::DetourHook(0x6739DD0, PossessedBy, Originals::PossessedBy);
	FMemoryLibrary::VFTHook(AFortPlayerPawn::GetDefaultObj()->VTable, 0x208, ServerHoistDBNOPlayer_Implementation);
	FMemoryLibrary::VFTHook(AFortPlayerPawnAthena::GetDefaultObj()->VTable, 0x208, ServerHoistDBNOPlayer_Implementation);
}