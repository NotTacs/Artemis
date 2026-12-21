#pragma once
#include "CoreMinimal.h"

struct FFileHelper
{
	static bool LoadFileToArray(TArray<uint8>& Result, const TCHAR* Filename)
	{
		const HANDLE File = CreateFileW(Filename, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (File == INVALID_HANDLE_VALUE)
		{
			return false;
		}

		LARGE_INTEGER FileSize{};
		bool bSuccess = GetFileSizeEx(File, &FileSize) && FileSize.QuadPart <= INT32_MAX;
		if (bSuccess)
		{
			Result.SetNumUninitialized(static_cast<int32>(FileSize.QuadPart));
			DWORD BytesRead = 0;
			bSuccess = ReadFile(File, Result.GetData(), static_cast<DWORD>(Result.Num()), &BytesRead, nullptr) && BytesRead == static_cast<DWORD>(Result.Num());
		}

		CloseHandle(File);
		return bSuccess;
	}

	static bool SaveArrayToFile(const TArray<uint8>& Array, const TCHAR* Filename)
	{
		const HANDLE File = CreateFileW(Filename, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
		if (File == INVALID_HANDLE_VALUE)
		{
			return false;
		}

		DWORD BytesWritten = 0;
		const bool bSuccess = WriteFile(File, Array.GetData(), static_cast<DWORD>(Array.Num()), &BytesWritten, nullptr) && BytesWritten == static_cast<DWORD>(Array.Num());
		CloseHandle(File);
		return bSuccess;
	}
};
