#include "pch.h"
#include "Engine/Source/Runtime/Core/Public/Misc/AssertionMacros.h"

DEFINE_LOG_CATEGORY_STATIC(LogOutputDevice, Log, All);

static std::wstring FormatAssertMessage(const TCHAR* Format, va_list Args)
{
	if (!Format || !*Format)
		return std::wstring();

	va_list ArgsCopy;
	va_copy(ArgsCopy, Args);
	const int Length = _vscwprintf(Format, ArgsCopy);
	va_end(ArgsCopy);
	if (Length <= 0)
		return std::wstring();

	std::vector<TCHAR> Message(size_t(Length) + 1);
	vswprintf_s(Message.data(), Message.size(), Format, Args);
	return std::wstring(Message.data());
}

static void LogAssertFailure(const TCHAR* Prefix, const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const std::wstring& Message)
{
	if (Message.empty())
		FMsg::Logf_Internal(File, Line, LogOutputDevice.GetCategoryName(), ELogVerbosity::Error, TEXT("%s: %hs [File:%hs] [Line: %d]"), Prefix, Expr, File, Line);
	else
		FMsg::Logf_Internal(File, Line, LogOutputDevice.GetCategoryName(), ELogVerbosity::Error, TEXT("%s: %hs [File:%hs] [Line: %d]\n%s"), Prefix, Expr, File, Line, Message.c_str());
}

bool FDebug::IsDebuggerPresent()
{
	return ::IsDebuggerPresent() != FALSE;
}

void FDebug::AssertFailed(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	const std::wstring Message = FormatAssertMessage(Format, Args);
	va_end(Args);

	LogAssertFailure(TEXT("Assertion failed"), Expr, File, Line, Message);
	UE_DEBUG_BREAK();
	ProcessFatalError();
}

bool FDebug::CheckVerifyFailedImpl(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	const std::wstring Message = FormatAssertMessage(Format, Args);
	va_end(Args);

	LogAssertFailure(TEXT("Assertion failed"), Expr, File, Line, Message);
	return IsDebuggerPresent();
}

bool FDebug::EnsureFailed(const ANSICHAR* Expr, const ANSICHAR* File, int32 Line, const TCHAR* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	const std::wstring Message = FormatAssertMessage(Format, Args);
	va_end(Args);

	LogAssertFailure(TEXT("Ensure condition failed"), Expr, File, Line, Message);
	return IsDebuggerPresent();
}

void FDebug::LowLevelFatalErrorHandler(const ANSICHAR* File, int32 Line, const TCHAR* Format, ...)
{
	va_list Args;
	va_start(Args, Format);
	const std::wstring Message = FormatAssertMessage(Format, Args);
	va_end(Args);

	FMsg::Logf_Internal(File, Line, LogOutputDevice.GetCategoryName(), ELogVerbosity::Error, TEXT("LowLevelFatalError [File:%hs] [Line: %d]\n%s"), File, Line, Message.c_str());
}

void FDebug::ProcessFatalError()
{
	::RaiseException(1, EXCEPTION_NONCONTINUABLE, 0, nullptr);
	__assume(false);
}
