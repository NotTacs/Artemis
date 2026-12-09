#pragma once
#include "CoreMinimal.h"

class FortPlayerController
{
public:
	static void ServerCreateBuildingActor_Implementation(AFortPlayerController* __this, FCreateBuildingActorData& CreateBuildingData);
	static bool FixUpCreateBuildingClassData(AFortPlayerController* __this,FBuildingClassData& BuildingClassData);
	static ABuildingSMActor* ServerCreateBuildingActorInternal(AFortPlayerController* __this, FBuildingClassData& BuildingClassData, FVector& BuildLoc, FRotator& BuildRot, bool bMirrored,
		float SyncKey, bool bIgnoreNativeActionCheck, bool bIgnoreCanAffordCheck, bool bIgnoreBuildingValidityCheck);

	static void ServerBeginEditingBuildingActor_Implementation(AFortPlayerController* __this, ABuildingSMActor* BuildingActorToEdit);
	static void ServerEditBuildingActor_Implementation(AFortPlayerController* __this, ABuildingSMActor* BuildingActorToEdit, UClass* NewBuildingClass, uint8 RotationIterations, bool bMirrored);
	static void ServerEndEditingBuildingActor_Implementation(AFortPlayerController* __this, ABuildingSMActor* BuildingActorToStopEditing);
	static void ServerPlayEmoteItem_Implementation(AFortPlayerController* __this, const UFortMontageItemDefinitionBase* EmoteAsset, float EmoteRandomNumber);
	static void ServerCombineInventoryItems_Implementation(AFortPlayerController* __this, FGuid TargetItemGuid, FGuid SourceItemGuid);
	static void DropAllItems(AFortPlayerController* __this, const UFortItemDefinition* IgnoreItemDef, const UFortItemDefinition* IgnoreItemDef2, bool bKeepMaterials, bool bSpawnPickups);
	static void DropAllItemsDeferred(AFortPlayerController* __this, const UFortItemDefinition* IgnoreItemDef, const UFortItemDefinition* IgnoreItemDef2, bool bKeepMaterials, bool bSpawnPickups, FFortPickupTossOverrideData TossOverrideData);
	static void DropItemsAsPickups_Static(TArray<UFortWorldItem*>& ItemsToDropViaPickup, AFortPawn* DestructionPawn, AFortInventory* Inventory, AFortPlayerController* FortPlayerController, int32 NumToDrop, int32 OriginalTotalNumItems, const TMulticastDelegate<void(AFortPickup*, int32)>* OnPickupSpawned, bool bTossPickups);
	static void DropItemsAsPickupsAsync(AFortPlayerController* __this, TArray<UFortWorldItem*>& ItemsToDropViaPickup, AFortPawn* DestructionPawn);
	static void DropItemsByCreativeTags(AFortPlayerController* __this, const TArray<FName>& DropCreativeTags, const TArray<FName>& IgnoreCreativeTags);
	static void DropItemsByCreativeTagsDeferred(AFortPlayerController* __this, TArray<FName> DropCreativeTags, TArray<FName> IgnoreCreativeTags, bool bSpawnPickups, FFortPickupTossOverrideData TossOverrideData);
	static void DropQueuedItemsAsPickups(AFortPlayerController* __this);
	static void DropSpecificItem(AFortPlayerController* __this, const UFortItemDefinition* DropItemDef, bool bSpawnPickups);
	static void DropSpecificItemDeferred(AFortPlayerController* __this, const UFortItemDefinition* DropItemDef, bool bSpawnPickups, FFortPickupTossOverrideData TossOverrideData);
	static void GivePlayerAmmo(AFortPlayerController* __this, int32 AmmoCount);
	static void ServerAcknowledgeDelayedQuickBarAction_Implementation(AFortPlayerController* __this, const TArray<uint32>& ProcessedActionIds);
	static void RemoveItemsFromPlayerByNameStateValue(AFortPlayerController* __this, EFortItemEntryState StateType, FName NameValue, bool bForceRemoval);
	static void LoadModule();
};