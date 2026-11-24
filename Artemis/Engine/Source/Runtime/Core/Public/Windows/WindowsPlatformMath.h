// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once
#include "Engine/Source/Runtime/Core/Public/HAL/Platform.h"

#if !PLATFORM_WINDOWS
	#error this code should only be included on Windows
#endif

#include <intrin.h>
#include <smmintrin.h>
#include "Engine/Source/Runtime/Core/Public/Microsoft/MicrosoftPlatformMath.h"

typedef FMicrosoftPlatformMathBase FWindowsPlatformMath;
typedef FWindowsPlatformMath FPlatformMath;
