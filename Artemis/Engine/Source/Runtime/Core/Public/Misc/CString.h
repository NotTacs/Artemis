#pragma once
#include "CoreMinimal.h"

template <typename T>
struct TCString
{
	typedef T CharType;

	static FORCEINLINE int32 Strlen(const CharType* String)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return (int32)wcslen(String); }
		else { return (int32)strlen(String); }
	}

	static FORCEINLINE int32 Strcmp(const CharType* String1, const CharType* String2)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return wcscmp(String1, String2); }
		else { return strcmp(String1, String2); }
	}

	static FORCEINLINE int32 Strncmp(const CharType* String1, const CharType* String2, SIZE_T Count)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return wcsncmp(String1, String2, Count); }
		else { return strncmp(String1, String2, Count); }
	}

	static FORCEINLINE int32 Stricmp(const CharType* String1, const CharType* String2)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wcsicmp(String1, String2); }
		else { return _stricmp(String1, String2); }
	}

	static FORCEINLINE int32 Strnicmp(const CharType* String1, const CharType* String2, SIZE_T Count)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wcsnicmp(String1, String2, Count); }
		else { return _strnicmp(String1, String2, Count); }
	}

	static FORCEINLINE const CharType* Strstr(const CharType* String, const CharType* Find)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return wcsstr(String, Find); }
		else { return strstr(String, Find); }
	}

	static FORCEINLINE int32 Atoi(const CharType* String)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wtoi(String); }
		else { return atoi(String); }
	}

	static FORCEINLINE int64 Atoi64(const CharType* String)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wtoi64(String); }
		else { return _atoi64(String); }
	}

	static FORCEINLINE float Atof(const CharType* String)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return (float)_wtof(String); }
		else { return (float)atof(String); }
	}

	static FORCEINLINE double Atod(const CharType* String)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wtof(String); }
		else { return atof(String); }
	}

	static FORCEINLINE int32 Strtoi(const CharType* Start, CharType** End, int32 Base)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return (int32)wcstol(Start, End, Base); }
		else { return (int32)strtol(Start, End, Base); }
	}

	static FORCEINLINE int64 Strtoi64(const CharType* Start, CharType** End, int32 Base)
	{
		if constexpr (std::is_same_v<CharType, wchar_t>) { return _wcstoi64(Start, End, Base); }
		else { return _strtoi64(Start, End, Base); }
	}
};

typedef TCString<TCHAR> FCString;
typedef TCString<ANSICHAR> FCStringAnsi;
