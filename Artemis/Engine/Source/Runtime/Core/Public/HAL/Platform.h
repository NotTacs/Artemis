#pragma once
#include "CoreMinimal.h"

#define PLATFORM_WINDOWS 1

typedef char ANSICHAR;

#if defined( _WIN64 )
	#define PLATFORM_64BITS					1
#else
	#define PLATFORM_64BITS					0
#endif

#define PLATFORM_ENABLE_VECTORINTRINSICS					1
#ifndef PLATFORM_MAYBE_HAS_SSE4_1
	#define PLATFORM_MAYBE_HAS_SSE4_1						1
#endif
#ifndef PLATFORM_ALWAYS_HAS_SSE4_1
	#define PLATFORM_ALWAYS_HAS_SSE4_1						0
#endif
#ifndef PLATFORM_ENABLE_POPCNT_INTRINSIC
	#define PLATFORM_ENABLE_POPCNT_INTRINSIC 0
#endif
#ifndef PLATFORM_ENABLE_VECTORINTRINSICS_NEON
	#define PLATFORM_ENABLE_VECTORINTRINSICS_NEON	0
#endif

#ifndef RESTRICT
	#define RESTRICT __restrict
#endif

#ifndef UE_NODISCARD
	#define UE_NODISCARD [[nodiscard]]
#endif

#ifndef MS_ALIGN
	#define MS_ALIGN(n) __declspec(align(n))
#endif

#ifndef GCC_ALIGN
	#define GCC_ALIGN(n)
#endif

#ifndef CONSTEXPR
	#define CONSTEXPR constexpr
#endif

#ifndef CORE_API
	#define CORE_API
#endif
