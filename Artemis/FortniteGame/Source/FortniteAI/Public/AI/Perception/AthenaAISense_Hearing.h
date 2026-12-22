#pragma once
#include "CoreMinimal.h"

class AthenaAISense_Hearing
{
private:
	class Originals
	{
	public:
		static inline float (*Update)(UAthenaAISense_Hearing* __this);
	};
public:
	static float Update(UAthenaAISense_Hearing* __this);
	static void LoadModule();
};