#pragma once
#include "CoreMinimal.h"

enum EConsoleVariableFlags
{
	ECVF_Default = 0x0,
	ECVF_SetByCode = 0x8000000,
};

class IConsoleVariable
{
public:
	void Set(const TCHAR* InValue, EConsoleVariableFlags SetBy = ECVF_SetByCode)
	{
		void (*SetInternal)(IConsoleVariable*, const TCHAR*, EConsoleVariableFlags) = decltype(SetInternal)((*reinterpret_cast<void***>(this))[0x10]);
		SetInternal(this, InValue, SetBy);
	}

	float GetFloat() const
	{
		float (*GetFloatInternal)(const IConsoleVariable*) = decltype(GetFloatInternal)((*reinterpret_cast<void* const* const*>(this))[0x13]);
		return GetFloatInternal(this);
	}

	void Set(float InValue, EConsoleVariableFlags SetBy = ECVF_SetByCode)
	{
		static void (*SetOriginal)(IConsoleVariable*, float, EConsoleVariableFlags) = decltype(SetOriginal)(InSDKUtils::GetImageBase() + 0x164E5B4);
		SetOriginal(this, InValue, SetBy);
	}
};

class IConsoleManager
{
public:
	IConsoleVariable* FindConsoleVariable(const TCHAR* Name, bool bTrackFrequentCalls = true) const
	{
		IConsoleVariable* (*FindConsoleVariableInternal)(const IConsoleManager*, const TCHAR*, bool) = decltype(FindConsoleVariableInternal)((*reinterpret_cast<void* const* const*>(this))[0x16]);
		return FindConsoleVariableInternal(this, Name, bTrackFrequentCalls);
	}

	static IConsoleManager* Get()
	{
		return *reinterpret_cast<IConsoleManager**>(InSDKUtils::GetImageBase() + 0xB2E3A38);
	}
};
