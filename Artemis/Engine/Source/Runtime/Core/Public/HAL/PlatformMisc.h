#pragma once
#include "CoreMinimal.h"

struct FWindowsPlatformMisc
{
	static void LowLevelOutputDebugString(const TCHAR* Message)
	{
		OutputDebugStringW(Message);
	}

	static void LowLevelOutputDebugStringf(const TCHAR* Format, ...)
	{
		va_list Args;
		va_start(Args, Format);
		const int32 Count = _vscwprintf(Format, Args);
		va_end(Args);
		if (Count <= 0)
		{
			return;
		}

		std::wstring Buffer(Count + 1, L'\0');
		va_start(Args, Format);
		vswprintf_s(Buffer.data(), Count + 1, Format, Args);
		va_end(Args);
		LowLevelOutputDebugString(Buffer.c_str());
	}

	static FString GetEnvironmentVariable(const TCHAR* VariableName)
	{
		const DWORD Length = ::GetEnvironmentVariableW(VariableName, nullptr, 0);
		if (Length == 0)
		{
			return FString();
		}

		FString Result;
		Result.SetNumUninitialized(Length);
		::GetEnvironmentVariableW(VariableName, Result.GetData(), Length);
		return Result;
	}
};

typedef FWindowsPlatformMisc FPlatformMisc;
