#include "pch.h"
#include "../../../Public/Athena/AI/FortAthenaBTTask_Interact.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortAthenaBTTask_Interact::OnTaskFinished(UFortAthenaBTTask_Interact* __this, UBehaviorTreeComponent* OwnerComp, FBTInteractTaskMemory* NodeMemory, EBTNodeResult TaskResult)
{
	UBlackboardComponent* BlackboardComp = OwnerComp->BlackboardComp;
	if (!BlackboardComp)
	{
		return;
	}

	EExecutionStatus ExecutionStatus = EExecutionStatus::ExecutionError;

	AFortAthenaAIBotController* BotController = Cast<AFortAthenaAIBotController>(OwnerComp->GetOwner());
	if (NodeMemory && BotController)
	{
		BlackboardComp->UnregisterObserversFrom(__this);
		NodeMemory->Clean();

		switch (TaskResult)
		{
		case EBTNodeResult::Succeeded:
			if (const UFortInteractContextInfo* InteractContextInfo = __this->GetInteractContextInfo(BlackboardComp))
			{
				AActor* ReceivingActor = InteractContextInfo->ReceivingActor;
				IFortInteractInterface* InteractInterface = Cast<IFortInteractInterface>(ReceivingActor);
				if (InteractInterface && BotController->PlayerBotPawn)
				{
					AFortPickup* Pickup = Cast<AFortPickup>(ReceivingActor);

					TInteractionType DesiredInteractionType = InteractInterface->GetAttemptInteractType(InteractContextInfo->InteractionBeingAttempted);
					if (Pickup)
					{
						DesiredInteractionType = IT_Simple;
					}
					else if (ReceivingActor->IsA<ABuildingContainer>())
					{
						DesiredInteractionType = IT_LongPress;
					}

					FInteractionType InteractType(BotController->PlayerBotPawn, DesiredInteractionType);
					InteractType.InteractionBeingAttempted = InteractContextInfo->InteractionBeingAttempted;

					if (InteractInterface->CanInteract(InteractType))
					{
						if (Pickup)
						{
							Pickup->SetPickupTarget(BotController->PlayerBotPawn, Pickup->GetFlyTime(), FVector::UpVector, true);
							Pickup->SetPickedUp(true);
						}
						else
						{
							InteractInterface->ServerOnAttemptInteract(InteractType);
						}
					}
				}
			}
			BotController->StopInteraction(EItemInteractionStatus::Completed);
			ExecutionStatus = EExecutionStatus::ExecutionSuccess;
			break;
		case EBTNodeResult::Failed:
		case EBTNodeResult::Aborted:
			BotController->StopInteraction(EItemInteractionStatus::Interrupted);
			break;
		default:
			ExecutionStatus = EExecutionStatus::ExecutionPending;
			break;
		}
	}

	SetExecutionStatus(BlackboardComp, __this->InteractExecutionStatusKeySelector.SelectedKeyID, ExecutionStatus);
}

void FortAthenaBTTask_Interact::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5ec79c0, OnTaskFinished);
}
