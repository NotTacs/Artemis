#pragma once
#include "CoreMinimal.h"

class FortVolumeActiveUsers
{
private:
	class Originals
	{
	public:
		static inline void (*AddPlayer)(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume);
		static inline bool (*RemovePlayer)(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume);
	};
public:
	static void EvaluateCreativeToolGrant(APlayerState* PlayerState, AFortVolume* Volume);
	static void RemoveCreativeTools(APlayerState* PlayerState);
	static void AddPlayer(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume);
	static bool RemovePlayer(FFortVolumeActiveUsers* __this, APlayerState* PlayerState, AFortVolume* Volume);
	static void LoadModule();
};
