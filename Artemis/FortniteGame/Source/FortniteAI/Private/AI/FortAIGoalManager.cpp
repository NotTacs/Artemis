#include "pch.h"
#include "../../Public/AI/FortAIGoalManager.h"
#include "FortniteGame\Source\FortniteAI\Public\AI\FortAIAssignment.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

AFortAIGoalManager* FortAIGoalManager::GetCurrent(UWorld* World)
{
	if (World)
	{
		if (const AFortGameModeZone* GameMode = Cast<AFortGameModeZone>(World->AuthorityGameMode))
		{
			return GameMode->AIGoalManager;
		}
	}

	return nullptr;
}

AFortAIGoalManager* FortAIGoalManager::GetCurrent(UObject* WorldContextObject)
{
	if (UWorld* World = WorldContextObject->GetWorld())
	{
		return FortAIGoalManager::GetCurrent(World);
	}

	return nullptr;
}

void FortAIGoalManager::RegisterAIForGoalDetection(AFortAIGoalManager* __this, UAIGoalComponent* AIToRegister)
{
	if (!AIToRegister->IsReadyToSelectGoals() || __this->ActiveAIAssignments.Contains(AIToRegister))
	{
		return;
	}

	FAIAssignmentInfo AssignmentInfo{};
	AssignmentInfo.CurrentAssignment.Reset();
	AssignmentInfo.CurrentGoal.Actor.Reset();
	AssignmentInfo.CurrentGoal.Location = FVector(MAX_flt);
	AssignmentInfo.CurrentGoal.bActorAlwaysPerceived = true;
	AssignmentInfo.TimeCurrentGoalWasChosen = -1.0f;
	for (float& TimeExited : AssignmentInfo.TimeExitedLastAssignmentOfType)
	{
		TimeExited = -1.0f;
	}
	AssignmentInfo.PreviousAssignment.Reset();
	AssignmentInfo.PreviousGoal.Actor.Reset();
	AssignmentInfo.PreviousGoal.Location = FVector(MAX_flt);
	AssignmentInfo.PreviousGoal.bActorAlwaysPerceived = true;
	AssignmentInfo.NextUpdateTime = -1.0f;

	FAIAssignmentInfo& ActiveAssignmentInfo = __this->ActiveAIAssignments.Add(AIToRegister, AssignmentInfo);
	__this->UpdateBestAssignmentInfoUsingEQS(AIToRegister, &ActiveAssignmentInfo);
}

void FortAIGoalManager::UnregisterAIForGoalDetection(AFortAIGoalManager* __this, UAIGoalComponent* AIToUnregister)
{
	FAIAssignmentInfo* AssignmentInfo = __this->ActiveAIAssignments.Find(AIToUnregister);
	if (!AssignmentInfo)
	{
		return;
	}

	AssignmentInfo->ClearInfo(AIToUnregister);
	__this->ActiveAIAssignments.Remove(AIToUnregister);
	__this->AssignmentUpdateGoalOwnerQueue.RemoveAll([AIToUnregister](const UAIGoalComponent* QueuedGoalOwner) { return QueuedGoalOwner == AIToUnregister; });
}

void FortAIGoalManager::OnAIEndPlay(AFortAIGoalManager* __this, UAIGoalComponent* EndPlayGoalOwner)
{
	if (__this->ActiveAIAssignments.Contains(EndPlayGoalOwner))
	{
		UnregisterAIForGoalDetection(__this, EndPlayGoalOwner);
	}
}

void FortAIGoalManager::RequestImmediateUpdate(AFortAIGoalManager* __this, UAIGoalComponent* AIGoalComponent)
{
	if (FAIAssignmentInfo* AssignmentInfo = __this->ActiveAIAssignments.Find(AIGoalComponent))
	{
		AssignmentInfo->NextUpdateTime = 0.0f;
	}
}

void FortAIGoalManager::NotifyOfNewPlayer(AFortAIGoalManager* __this, APawn* NewPlayer)
{
	UFortAIAssignment* DefaultAttackPlayersAssignment = __this->DefaultAttackPlayersAssignment;
	if (!NewPlayer || !DefaultAttackPlayersAssignment)
	{
		return;
	}

	for (const FFortAIGoal& Goal : DefaultAttackPlayersAssignment->Goals)
	{
		if (Goal.Actor.Get() == NewPlayer)
		{
			return;
		}
	}

	FFortAIGoal NewGoal{};
	NewGoal.Actor = NewPlayer;
	NewGoal.Location = FVector(MAX_flt);
	NewGoal.bActorAlwaysPerceived = true;
	DefaultAttackPlayersAssignment->Goals.Add(NewGoal);
}

bool FortAIGoalManager::HasValidEnemyTags(AFortAIGoalManager* __this, const UAIGoalComponent* GoalComponent, const AActor* PossibleEnemy)
{
	if (!PossibleEnemy)
	{
		return false;
	}

	const IGameplayTagAssetInterface* TagInterface = static_cast<const IGameplayTagAssetInterface*>(const_cast<AActor*>(PossibleEnemy)->GetInterfaceAddress(IGameplayTagAssetInterface::StaticClass()));
	if (!TagInterface)
	{
		return false;
	}

	const FPawnGoalSelectionCriteria* PawnGoalSelectionCriteria = FPawnGoalSelectionTableEntry::GetPawnGoalSelectionCriteria(GoalComponent, __this->PawnGoalSelectionTable);
	if (PawnGoalSelectionCriteria->IncludeEnemiesWithTags.GameplayTags.Num() && !TagInterface->HasAnyMatchingGameplayTagsNative(PawnGoalSelectionCriteria->IncludeEnemiesWithTags))
	{
		return false;
	}

	return !TagInterface->HasAnyMatchingGameplayTagsNative(PawnGoalSelectionCriteria->ExcludeEnemiesWithTags);
}

UFortAIAssignment* FortAIGoalManager::FindAssignmentInList(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList)
{
	for (UFortAIAssignment* Assignment : AssignmentList)
	{
		if (!Assignment || Assignment->AssignmentIdentifier.AssignmentType != AssignmentIdentifier.AssignmentType)
		{
			continue;
		}

		const TArray<FGameplayTag>& AssignmentTags = Assignment->AssignmentIdentifier.AssignmentGameplayTags.GameplayTags;
		const TArray<FGameplayTag>& IdentifierTags = AssignmentIdentifier.AssignmentGameplayTags.GameplayTags;
		if (AssignmentTags.Num() != IdentifierTags.Num())
		{
			continue;
		}

		bool bTagsMatch = true;
		for (const FGameplayTag& Tag : IdentifierTags)
		{
			if (!AssignmentTags.Contains(Tag))
			{
				bTagsMatch = false;
				break;
			}
		}

		if (bTagsMatch && (AssignmentIdentifier.AssignmentType == EAssignmentType::Encounter || Assignment->AssignmentIdentifier.AssignmentTeam == AssignmentIdentifier.AssignmentTeam))
		{
			return Assignment;
		}
	}

	return nullptr;
}

UFortAIAssignment* FortAIGoalManager::FindOrCreateAssignmentForGoalComponent(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, UAIGoalComponent* GoalComponent, UFortAIAssignmentSettings* OptionalAssignmentSettings)
{
	if (!GoalComponent)
	{
		return nullptr;
	}

	UFortAIAssignmentSettings* AssignmentSettings = OptionalAssignmentSettings;
	if (!AssignmentSettings)
	{
		if (AssignmentIdentifier.AssignmentType == EAssignmentType::Encounter || AssignmentIdentifier.AssignmentType == EAssignmentType::World)
		{
			AssignmentSettings = __this->DefaultEncounterAssignmentSettings;
		}
		else if (AssignmentIdentifier.AssignmentType == EAssignmentType::Enemy)
		{
			AssignmentSettings = __this->DefaultEnemyAssignmentSettings;
		}
	}

	UFortAIEncounterInfo* EncounterInfo = GoalComponent->GetEncounterInfo();
	TArray<UFortAIAssignment*>* AssignmentList = nullptr;
	switch (AssignmentIdentifier.AssignmentType)
	{
	case EAssignmentType::Encounter:
		AssignmentList = EncounterInfo ? &EncounterInfo->EncounterAssignments : nullptr;
		break;
	case EAssignmentType::World:
		AssignmentList = &__this->WorldAssignments;
		break;
	case EAssignmentType::Enemy:
		AssignmentList = &__this->WorldEnemyAssignments;
		break;
	default:
		break;
	}

	if (!AssignmentList)
	{
		return nullptr;
	}

	if (UFortAIAssignment* ExistingAssignment = FindAssignmentInList(__this, AssignmentIdentifier, *AssignmentList))
	{
		return ExistingAssignment;
	}

	if (!AssignmentSettings)
	{
		return nullptr;
	}

	UFortAIAssignment* Assignment = FortAIAssignment::CreateAssignment(__this, AssignmentSettings, AssignmentIdentifier);
	if (Assignment)
	{
		AssignmentList->Add(Assignment);
	}

	return Assignment;
}

int32 FortAIGoalManager::GetNumberOfTimesGoalIsMarkedForFrustrationDiscouragement(AFortAIGoalManager* __this, UAIGoalComponent* AIGoalComponent, const FFortAIGoalInfo& GoalInfo)
{
	const FAIAssignmentInfo* AssignmentInfo = __this->ActiveAIAssignments.Find(AIGoalComponent);
	UWorld* World = __this->GetWorld();
	if (!AssignmentInfo || !World)
	{
		return 0;
	}

	for (const FAIDiscouragedGoalTimer& DiscouragedGoalTimer : AssignmentInfo->DiscouragedGoalTimers)
	{
		if (DiscouragedGoalTimer.DiscouragedGoalInfo.Actor == GoalInfo.Actor)
		{
			return World->GetTimeSeconds() < DiscouragedGoalTimer.ExpirationTime ? DiscouragedGoalTimer.NumberOfTimesMarkedForDiscouragement : 0;
		}
	}

	return 0;
}

void FortAIGoalManager::GetValidGoalEnemiesForGoalComponentEQI(AFortAIGoalManager* __this, UAIGoalComponent* GoalComponent, FEnvQueryInstance& OutQueryInstanceForValidGoals)
{
	UWorld* World = __this->GetWorld();
	if (!World)
	{
		return;
	}

	TArray<AActor*> Pawns;
	UGameplayStatics::GetAllActorsOfClass(World, APawn::StaticClass(), &Pawns);
	for (AActor* Pawn : Pawns)
	{
		if (!Pawn || !GoalComponent->IsTargetValid(Pawn) || !HasValidEnemyTags(__this, GoalComponent, Pawn))
		{
			continue;
		}

		FFortAIAssignmentGoalInfo AssignmentGoalInfo{};
		AssignmentGoalInfo.GoalInfo.Actor = Pawn;
		AssignmentGoalInfo.GoalInfo.Location = FVector(MAX_flt);
		AssignmentGoalInfo.GoalInfo.bActorAlwaysPerceived = false;
		AssignmentGoalInfo.Assignment.Reset();
		UFortQueryItemType_Goal::AddItemData(OutQueryInstanceForValidGoals, AssignmentGoalInfo);
	}
}

void FortAIGoalManager::GetSpecificAssignmentGoalsEQI(AFortAIGoalManager* __this, UFortAIAssignment* Assignment, UAIGoalComponent* GoalComponent, FEnvQueryInstance& OutQueryInstance)
{
	if (Assignment && FortAIAssignment::IsValidFor(Assignment, GoalComponent))
	{
		FortAIAssignment::AddValidGoalsForAIToEQI(Assignment, GoalComponent, OutQueryInstance);
	}
}

void FortAIGoalManager::AddGoalToAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const FFortAIGoalInfo& GoalInfo)
{
	if (UFortAIAssignment* Assignment = FindAssignmentInList(__this, AssignmentIdentifier, AssignmentList))
	{
		FortAIAssignment::AddGoalUsingGoalInfo(Assignment, GoalInfo);
	}
}

void FortAIGoalManager::AddGoalsToAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const TArray<FFortAIGoalInfo>& GoalInfos)
{
	if (UFortAIAssignment* Assignment = FindAssignmentInList(__this, AssignmentIdentifier, AssignmentList))
	{
		for (const FFortAIGoalInfo& GoalInfo : GoalInfos)
		{
			FortAIAssignment::AddGoalUsingGoalInfo(Assignment, GoalInfo);
		}
	}
}

void FortAIGoalManager::RemoveGoalFromAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const FFortAIGoalInfo& GoalInfo)
{
	if (UFortAIAssignment* Assignment = FindAssignmentInList(__this, AssignmentIdentifier, AssignmentList))
	{
		FortAIAssignment::RemoveGoalUsingGoalInfo(Assignment, GoalInfo);
	}
}

void FortAIGoalManager::RemoveGoalsFromAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<UFortAIAssignment*>& AssignmentList, const TArray<FFortAIGoalInfo>& GoalInfos)
{
	if (UFortAIAssignment* Assignment = FindAssignmentInList(__this, AssignmentIdentifier, AssignmentList))
	{
		for (const FFortAIGoalInfo& GoalInfo : GoalInfos)
		{
			FortAIAssignment::RemoveGoalUsingGoalInfo(Assignment, GoalInfo);
		}
	}
}

void FortAIGoalManager::RemoveAssignment(AFortAIGoalManager* __this, const FFortAIAssignmentIdentifier& AssignmentIdentifier, UFortAIEncounterInfo* EncounterInfo)
{
	TArray<UFortAIAssignment*>* AssignmentList = nullptr;
	switch (AssignmentIdentifier.AssignmentType)
	{
	case EAssignmentType::Encounter:
		AssignmentList = EncounterInfo ? &EncounterInfo->EncounterAssignments : nullptr;
		break;
	case EAssignmentType::World:
		AssignmentList = &__this->WorldAssignments;
		break;
	default:
		break;
	}

	if (!AssignmentList)
	{
		return;
	}

	if (UFortAIAssignment* Assignment = FindAssignmentInList(__this, AssignmentIdentifier, *AssignmentList))
	{
		AssignmentList->RemoveSingle(Assignment);
	}
}

void FortAIGoalManager::CreateWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& WorldAssignmentIdentifier, UFortAIAssignmentSettings* AssignmentSettings, TSubclassOf<UFortAIGoalProvider> GoalProvider, FFortAIAssignmentIdentifier& AssignmentIdentifier, EAssignmentCreationResult& CreationResult)
{
	CreationResult = EAssignmentCreationResult::AssignmentNotFoundOrCreated;

	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(WorldContextObject) : nullptr;
	if (!AIGoalManager)
	{
		return;
	}

	AssignmentIdentifier.AssignmentType = EAssignmentType::World;
	AssignmentIdentifier.AssignmentGameplayTags = WorldAssignmentIdentifier.AssignmentGameplayTags;
	AssignmentIdentifier.AssignmentTeam = WorldAssignmentIdentifier.AssignmentTeam;

	if (FindAssignmentInList(AIGoalManager, AssignmentIdentifier, AIGoalManager->WorldAssignments))
	{
		CreationResult = EAssignmentCreationResult::AssignmentFound;
		return;
	}

	if (!AssignmentSettings)
	{
		return;
	}

	if (UFortAIAssignment* Assignment = FortAIAssignment::CreateAssignment(AIGoalManager, AssignmentSettings, AssignmentIdentifier))
	{
		AIGoalManager->WorldAssignments.Add(Assignment);
		CreationResult = EAssignmentCreationResult::AssignmentCreated;
	}
}

void FortAIGoalManager::AddGoalToWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const FFortAIGoalInfo& GoalInfo)
{
	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(WorldContextObject) : nullptr;
	if (AIGoalManager && AssignmentIdentifier.AssignmentType == EAssignmentType::World)
	{
		AddGoalToAssignment(AIGoalManager, AssignmentIdentifier, AIGoalManager->WorldAssignments, GoalInfo);
	}
}

void FortAIGoalManager::AddGoalsToWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<FFortAIGoalInfo>& GoalInfos)
{
	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(WorldContextObject) : nullptr;
	if (AIGoalManager && AssignmentIdentifier.AssignmentType == EAssignmentType::World)
	{
		AddGoalsToAssignment(AIGoalManager, AssignmentIdentifier, AIGoalManager->WorldAssignments, GoalInfos);
	}
}

void FortAIGoalManager::RemoveGoalFromWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const FFortAIGoalInfo& GoalInfo)
{
	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(WorldContextObject) : nullptr;
	if (AIGoalManager && AssignmentIdentifier.AssignmentType == EAssignmentType::World)
	{
		RemoveGoalFromAssignment(AIGoalManager, AssignmentIdentifier, AIGoalManager->WorldAssignments, GoalInfo);
	}
}

void FortAIGoalManager::RemoveGoalsFromWorldAssignment(UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier, const TArray<FFortAIGoalInfo>& GoalInfos)
{
	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(WorldContextObject) : nullptr;
	if (AIGoalManager && AssignmentIdentifier.AssignmentType == EAssignmentType::World)
	{
		RemoveGoalsFromAssignment(AIGoalManager, AssignmentIdentifier, AIGoalManager->WorldAssignments, GoalInfos);
	}
}

void FortAIGoalManager::RemoveWorldAssignment(const UObject* WorldContextObject, const FFortAIAssignmentIdentifier& AssignmentIdentifier)
{
	AFortAIGoalManager* AIGoalManager = WorldContextObject ? GetCurrent(const_cast<UObject*>(WorldContextObject)) : nullptr;
	if (!AIGoalManager)
	{
		return;
	}

	FFortAIAssignmentIdentifier WorldAssignmentIdentifier = AssignmentIdentifier;
	WorldAssignmentIdentifier.AssignmentType = EAssignmentType::World;
	RemoveAssignment(AIGoalManager, WorldAssignmentIdentifier, nullptr);
}

DEFINE_FUNCTION(FortAIGoalManager::execCreateWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, WorldAssignmentIdentifier);
	P_GET_OBJECT(UFortAIAssignmentSettings, AssignmentSettings);
	P_GET_OBJECT(UClass, GoalProvider);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_GET_ENUM_REF(EAssignmentCreationResult, CreationResult);
	P_FINISH;
	P_NATIVE_BEGIN;
	CreateWorldAssignment(WorldContextObject, WorldAssignmentIdentifier, AssignmentSettings, GoalProvider, AssignmentIdentifier, CreationResult);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAIGoalManager::execAddGoalToWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_GET_STRUCT_REF(FFortAIGoalInfo, GoalInfo);
	P_FINISH;
	P_NATIVE_BEGIN;
	AddGoalToWorldAssignment(WorldContextObject, AssignmentIdentifier, GoalInfo);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAIGoalManager::execAddGoalsToWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_GET_TARRAY_REF(FFortAIGoalInfo, GoalInfos);
	P_FINISH;
	P_NATIVE_BEGIN;
	AddGoalsToWorldAssignment(WorldContextObject, AssignmentIdentifier, GoalInfos);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAIGoalManager::execRemoveGoalFromWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_GET_STRUCT_REF(FFortAIGoalInfo, GoalInfo);
	P_FINISH;
	P_NATIVE_BEGIN;
	RemoveGoalFromWorldAssignment(WorldContextObject, AssignmentIdentifier, GoalInfo);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAIGoalManager::execRemoveGoalsFromWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_GET_TARRAY_REF(FFortAIGoalInfo, GoalInfos);
	P_FINISH;
	P_NATIVE_BEGIN;
	RemoveGoalsFromWorldAssignment(WorldContextObject, AssignmentIdentifier, GoalInfos);
	P_NATIVE_END;
}

DEFINE_FUNCTION(FortAIGoalManager::execRemoveWorldAssignment)
{
	P_GET_OBJECT(UObject, WorldContextObject);
	P_GET_STRUCT_REF(FFortAIAssignmentIdentifier, AssignmentIdentifier);
	P_FINISH;
	P_NATIVE_BEGIN;
	RemoveWorldAssignment(WorldContextObject, AssignmentIdentifier);
	P_NATIVE_END;
}

void FortAIGoalManager::LoadModule()
{
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"CreateWorldAssignment", EFindName::FNAME_Add)), execCreateWorldAssignment);
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"AddGoalToWorldAssignment", EFindName::FNAME_Add)), execAddGoalToWorldAssignment);
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"AddGoalsToWorldAssignment", EFindName::FNAME_Add)), execAddGoalsToWorldAssignment);
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"RemoveGoalFromWorldAssignment", EFindName::FNAME_Add)), execRemoveGoalFromWorldAssignment);
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"RemoveGoalsFromWorldAssignment", EFindName::FNAME_Add)), execRemoveGoalsFromWorldAssignment);
	FMemoryLibrary::ExecHook(AFortAIGoalManager::StaticClass()->FindFunctionByName(FName(L"RemoveWorldAssignment", EFindName::FNAME_Add)), execRemoveWorldAssignment);
}