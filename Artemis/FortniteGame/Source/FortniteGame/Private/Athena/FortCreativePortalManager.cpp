#include "pch.h"
#include "../../Public/Athena/FortCreativePortalManager.h"
#include "../../Public/Athena/FortPlayerControllerAthena.h"
#include "../../Public/Athena/FortAthenaCreativePortal.h"
#include "Engine/Source/Runtime/Engine/Classes/Kismet/MemoryLibrary.h"

void FortCreativePortalManager::ReservePortal(AFortCreativePortalManager* __this, AFortPlayerControllerAthena* PlayerController)
{
	if (!PlayerController)
	{
		return;
	}

	if (AFortAthenaCreativePortal* AvailablePortal = __this->GetAvailablePortal(PlayerController))
	{
		FortPlayerControllerAthena::OnPlayerPortalReserved(PlayerController, AvailablePortal);
		return;
	}

	UE_LOG(LogFort, Warning, TEXT("Out of available portals!"));

	TWeakObjectPtr<AFortPlayerControllerAthena> PendingReservation;
	PendingReservation = PlayerController;
	__this->PendingPortalReservations.Add(PendingReservation);
}

void FortCreativePortalManager::ReleasePortal(AFortCreativePortalManager* __this, AFortAthenaCreativePortal* PortalToRelease)
{
	if (PortalToRelease)
	{
		FortAthenaCreativePortal::ReleasePortal(PortalToRelease);
	}

	Originals::ReleasePortal(__this, PortalToRelease);
}

void FortCreativePortalManager::UpdateAllPortalStatus(AFortCreativePortalManager* __this)
{
	static void (*AFortCreativePortalManager__UpdateAllPortalStatus)(AFortCreativePortalManager* __this) = decltype(AFortCreativePortalManager__UpdateAllPortalStatus)(InSDKUtils::GetImageBase() + 0x5f813cc);
	AFortCreativePortalManager__UpdateAllPortalStatus(__this);
}

void FortCreativePortalManager::LoadModule()
{
	FMemoryLibrary::DetourHook(0x5f79aec, ReleasePortal, Originals::ReleasePortal);
}