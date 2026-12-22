#pragma once
#include "CoreMinimal.h"

class FortAIPawn
{
private:
	class Originals
	{
	public:
		static inline void (*UnPossessed)(AFortAIPawn* __this);
		static inline void (*HandleDeathNotifications)(AFortAIPawn* __this);
	};
public:
	static void UnPossessed(AFortAIPawn* __this);
	static void HandleDeathNotifications(AFortAIPawn* __this);
	static void LoadModule();
};