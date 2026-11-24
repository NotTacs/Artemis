#pragma once
#include "CoreMinimal.h"

#define DO_CHECK 1
#define DO_GUARD_SLOW 0
#define DO_ENSURE 1

#ifndef LIKELY
#define LIKELY(x) (!!(x))
#endif

#ifndef UNLIKELY
#define UNLIKELY(x) (!!(x))
#endif

#ifndef FORCENOINLINE
#define FORCENOINLINE __declspec(noinline)
#endif

#define PLATFORM_BREAK() (__nop(), __debugbreak())
#define UE_DEBUG_BREAK() ((void)(FDebug::IsDebuggerPresent() && (PLATFORM_BREAK(), 1)))
#define CA_ASSUME(Expr) __assume(Expr)

struct FDebug
{
	static bool IsDebuggerPresent();
	static void AssertFailed(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format = TEXT(""), ...);
	static bool CheckVerifyFailedImpl(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format, ...);
	static bool EnsureFailed(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format, ...);
	static void LowLevelFatalErrorHandler(const ANSICHAR* File, int32 Line, const TCHAR* Format = TEXT(""), ...);
	[[noreturn]] static void ProcessFatalError();
};

struct FRecursionScopeMarker
{
	FRecursionScopeMarker(uint16& InCounter)
		: Counter(InCounter)
	{
		++Counter;
	}

	~FRecursionScopeMarker()
	{
		--Counter;
	}

	uint16& Counter;
};

#if DO_CHECK
#define UE_CHECK_IMPL(Expr) \
	{ \
		if (UNLIKELY(!(Expr))) \
		{ \
			if (FDebug::CheckVerifyFailedImpl(#Expr, __FILE__, __LINE__, TEXT(""))) \
			{ \
				PLATFORM_BREAK(); \
			} \
			FDebug::ProcessFatalError(); \
		} \
	}

#define UE_CHECK_F_IMPL(Expr, Format, ...) \
	{ \
		if (UNLIKELY(!(Expr))) \
		{ \
			if (FDebug::CheckVerifyFailedImpl(#Expr, __FILE__, __LINE__, Format, ##__VA_ARGS__)) \
			{ \
				PLATFORM_BREAK(); \
			} \
			FDebug::ProcessFatalError(); \
		} \
	}

#define check(Expr) UE_CHECK_IMPL(Expr)
#define checkf(Expr, Format, ...) UE_CHECK_F_IMPL(Expr, Format, ##__VA_ARGS__)
#define verify(Expr) UE_CHECK_IMPL(Expr)
#define verifyf(Expr, Format, ...) UE_CHECK_F_IMPL(Expr, Format, ##__VA_ARGS__)
#define checkCode(Code) do { Code; } while (false)
#define checkNoEntry() check(!"Enclosing block should never be called")
#define checkNoReentry() { static bool s_beenHere##__LINE__ = false; check(!s_beenHere##__LINE__); s_beenHere##__LINE__ = true; }
#define checkNoRecursion() static uint16 RecursionCounter##__LINE__ = 0; check(RecursionCounter##__LINE__ == 0); const FRecursionScopeMarker ScopeMarker##__LINE__(RecursionCounter##__LINE__)
#define unimplemented() check(!"Unimplemented function called")
#else
#define check(Expr) { CA_ASSUME(Expr); }
#define checkf(Expr, Format, ...) { CA_ASSUME(Expr); }
#define verify(Expr) { if (UNLIKELY(!(Expr))) { CA_ASSUME(false); } }
#define verifyf(Expr, Format, ...) { if (UNLIKELY(!(Expr))) { CA_ASSUME(false); } }
#define checkCode(Code) {}
#define checkNoEntry() {}
#define checkNoReentry() {}
#define checkNoRecursion() {}
#define unimplemented() {}
#endif

#if DO_GUARD_SLOW
#define checkSlow(Expr) check(Expr)
#define checkfSlow(Expr, Format, ...) checkf(Expr, Format, ##__VA_ARGS__)
#define verifySlow(Expr) check(Expr)
#else
#define checkSlow(Expr) {}
#define checkfSlow(Expr, Format, ...) {}
#define verifySlow(Expr) { if (UNLIKELY(!(Expr))) { CA_ASSUME(false); } }
#endif

#if DO_ENSURE
#define UE_ENSURE_IMPL(Capture, Always, InExpression, ...) \
	(LIKELY(!!(InExpression)) || ([Capture]() -> bool \
	{ \
		static bool bExecuted = false; \
		if (!bExecuted || Always) \
		{ \
			bExecuted = true; \
			if (FDebug::EnsureFailed(#InExpression, __FILE__, __LINE__, ##__VA_ARGS__)) \
			{ \
				PLATFORM_BREAK(); \
			} \
		} \
		return false; \
	}()))

#define ensure(InExpression) UE_ENSURE_IMPL( , false, InExpression, TEXT(""))
#define ensureMsgf(InExpression, InFormat, ...) UE_ENSURE_IMPL(&, false, InExpression, InFormat, ##__VA_ARGS__)
#define ensureAlways(InExpression) UE_ENSURE_IMPL( , true, InExpression, TEXT(""))
#define ensureAlwaysMsgf(InExpression, InFormat, ...) UE_ENSURE_IMPL(&, true, InExpression, InFormat, ##__VA_ARGS__)
#else
#define ensure(InExpression) (!!(InExpression))
#define ensureMsgf(InExpression, InFormat, ...) (!!(InExpression))
#define ensureAlways(InExpression) (!!(InExpression))
#define ensureAlwaysMsgf(InExpression, InFormat, ...) (!!(InExpression))
#endif

#define LowLevelFatalError(Format, ...) \
	{ \
		FDebug::LowLevelFatalErrorHandler(__FILE__, __LINE__, Format, ##__VA_ARGS__); \
		UE_DEBUG_BREAK(); \
		FDebug::ProcessFatalError(); \
	}
