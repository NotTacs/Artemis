#pragma once
#include "CoreMinimal.h"

class IFileManager
{
public:
	static IFileManager& Get()
	{
		static IFileManager FileManager;
		return FileManager;
	}

	bool FileExists(const TCHAR* Filename) const
	{
		const DWORD Attributes = GetFileAttributesW(Filename);
		return Attributes != INVALID_FILE_ATTRIBUTES && !(Attributes & FILE_ATTRIBUTE_DIRECTORY);
	}

	bool Delete(const TCHAR* Filename) const
	{
		return DeleteFileW(Filename) != 0;
	}

	bool Move(const TCHAR* Dest, const TCHAR* Src, bool bReplace = true) const
	{
		return MoveFileExW(Src, Dest, bReplace ? MOVEFILE_REPLACE_EXISTING : 0) != 0;
	}

	bool MakeDirectory(const TCHAR* Path, bool Tree = false) const
	{
		if (Tree)
		{
			const FString Directory(Path);
			for (int32 Index = 1; Index < Directory.Len(); Index++)
			{
				if (Directory[Index] == TEXT('/') || Directory[Index] == TEXT('\\'))
				{
					CreateDirectoryW(*Directory.Left(Index), nullptr);
				}
			}
		}

		return CreateDirectoryW(Path, nullptr) || GetLastError() == ERROR_ALREADY_EXISTS;
	}
};
