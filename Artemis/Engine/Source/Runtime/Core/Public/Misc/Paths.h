#pragma once
#include "CoreMinimal.h"
#include "Engine/Source/Runtime/Core/Public/HAL/PlatformMisc.h"

class FPaths
{
public:
	static FString ProjectSavedDir()
	{
		return FPlatformMisc::GetEnvironmentVariable(TEXT("LOCALAPPDATA")) + TEXT("/FortniteGame/Saved/");
	}

	static FString GetPath(const FString& InPath)
	{
		for (int32 Index = InPath.Len() - 1; Index >= 0; Index--)
		{
			if (InPath[Index] == TEXT('/') || InPath[Index] == TEXT('\\'))
			{
				return InPath.Left(Index);
			}
		}

		return FString();
	}

	static FString Combine(const FString& PathA, const FString& PathB)
	{
		if (PathA.IsEmpty())
		{
			return PathB;
		}

		const TCHAR LastChar = PathA[PathA.Len() - 1];
		return LastChar == TEXT('/') || LastChar == TEXT('\\') ? PathA + PathB : PathA + TEXT("/") + PathB;
	}

	template<typename... PathTypes>
	static FString Combine(const FString& PathA, const FString& PathB, const PathTypes&... Paths)
	{
		return Combine(Combine(PathA, PathB), Paths...);
	}
};
