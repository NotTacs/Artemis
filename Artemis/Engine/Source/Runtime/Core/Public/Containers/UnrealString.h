#pragma once
#include "CoreMinimal.h"

namespace UnrealStringPrivate
{
	inline const wchar_t* Stristr(const wchar_t* Str, const wchar_t* Find)
	{
		if (!Str || !Find)
		{
			return nullptr;
		}

		const size_t FindLength = wcslen(Find);
		if (FindLength == 0)
		{
			return Str;
		}

		for (; *Str; ++Str)
		{
			if (_wcsnicmp(Str, Find, FindLength) == 0)
			{
				return Str;
			}
		}

		return nullptr;
	}

	inline const wchar_t* Strstr(const wchar_t* Str, const wchar_t* Find, ESearchCase SearchCase)
	{
		return SearchCase == ESearchCase::IgnoreCase ? Stristr(Str, Find) : wcsstr(Str, Find);
	}

	inline bool IsNumeric(const wchar_t* Str)
	{
		if (*Str == L'-' || *Str == L'+')
		{
			Str++;
		}

		bool bHasDot = false;
		while (*Str != L'\0')
		{
			if (*Str == L'.')
			{
				if (bHasDot)
				{
					return false;
				}
				bHasDot = true;
			}
			else if (!iswdigit(*Str))
			{
				return false;
			}

			++Str;
		}

		return true;
	}
}

inline bool UC::FString::Equals(const FString& Other, ESearchCase SearchCase = ESearchCase::CaseSensitive) const
{
	const int32 Num = Len();
	const int32 OtherNum = Other.Len();

	if (Num != OtherNum)
	{
		return false;
	}

	if (Num == 0)
	{
		return true;
	}

	return SearchCase == ESearchCase::CaseSensitive ? wcscmp(**this, *Other) == 0 : _wcsicmp(**this, *Other) == 0;
}

inline UC::int32 UC::FString::Compare(const FString& Other, ESearchCase SearchCase = ESearchCase::CaseSensitive) const
{
	return SearchCase == ESearchCase::CaseSensitive ? wcscmp(**this, *Other) : _wcsicmp(**this, *Other);
}

inline bool UC::FString::StartsWith(const wchar_t* InPrefix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const
{
	if (!InPrefix || *InPrefix == 0)
	{
		return false;
	}

	const size_t PrefixLength = wcslen(InPrefix);
	return SearchCase == ESearchCase::IgnoreCase ? _wcsnicmp(**this, InPrefix, PrefixLength) == 0 : wcsncmp(**this, InPrefix, PrefixLength) == 0;
}

inline bool UC::FString::StartsWith(const FString& InPrefix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const
{
	return InPrefix.Len() > 0 && StartsWith(*InPrefix, SearchCase);
}

inline bool UC::FString::EndsWith(const wchar_t* InSuffix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const
{
	if (!InSuffix || *InSuffix == 0)
	{
		return false;
	}

	const int32 ThisLen = Len();
	const int32 SuffixLen = static_cast<int32>(wcslen(InSuffix));
	if (SuffixLen > ThisLen)
	{
		return false;
	}

	const wchar_t* StrPtr = **this + ThisLen - SuffixLen;
	return SearchCase == ESearchCase::IgnoreCase ? _wcsicmp(StrPtr, InSuffix) == 0 : wcscmp(StrPtr, InSuffix) == 0;
}

inline bool UC::FString::EndsWith(const FString& InSuffix, ESearchCase SearchCase = ESearchCase::IgnoreCase) const
{
	return InSuffix.Len() > 0 && EndsWith(*InSuffix, SearchCase);
}

inline UC::int32 UC::FString::Find(const wchar_t* SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart, int32 StartPosition = INDEX_NONE) const
{
	if (!SubStr)
	{
		return INDEX_NONE;
	}

	if (SearchDir == ESearchDir::FromStart)
	{
		const wchar_t* Start = **this;
		if (StartPosition != INDEX_NONE)
		{
			Start += std::clamp(StartPosition, 0, Len());
		}

		const wchar_t* Tmp = UnrealStringPrivate::Strstr(Start, SubStr, SearchCase);
		return Tmp ? static_cast<int32>(Tmp - **this) : INDEX_NONE;
	}

	if (SearchCase == ESearchCase::IgnoreCase)
	{
		return ToUpper().Find(FString(SubStr).ToUpper(), ESearchCase::CaseSensitive, SearchDir, StartPosition);
	}

	const int32 SearchStringLength = (std::max)(1, static_cast<int32>(wcslen(SubStr)));
	if (StartPosition == INDEX_NONE || StartPosition >= Len())
	{
		StartPosition = Len();
	}

	for (int32 i = StartPosition - SearchStringLength; i >= 0; i--)
	{
		int32 j;
		for (j = 0; SubStr[j]; j++)
		{
			if ((*this)[i + j] != SubStr[j])
			{
				break;
			}
		}

		if (!SubStr[j])
		{
			return i;
		}
	}

	return INDEX_NONE;
}

inline UC::int32 UC::FString::Find(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart, int32 StartPosition = INDEX_NONE) const
{
	return Find(*SubStr, SearchCase, SearchDir, StartPosition);
}

inline bool UC::FString::Contains(const wchar_t* SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart) const
{
	return Find(SubStr, SearchCase, SearchDir) != INDEX_NONE;
}

inline bool UC::FString::Contains(const FString& SubStr, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart) const
{
	return Find(*SubStr, SearchCase, SearchDir) != INDEX_NONE;
}

inline bool UC::FString::FindChar(wchar_t InChar, int32& Index) const
{
	const int32 Length = Len();
	for (int32 CharIndex = 0; CharIndex < Length; CharIndex++)
	{
		if ((*this)[CharIndex] == InChar)
		{
			Index = CharIndex;
			return true;
		}
	}

	Index = INDEX_NONE;
	return false;
}

inline bool UC::FString::FindLastChar(wchar_t InChar, int32& Index) const
{
	for (int32 CharIndex = Len() - 1; CharIndex >= 0; CharIndex--)
	{
		if ((*this)[CharIndex] == InChar)
		{
			Index = CharIndex;
			return true;
		}
	}

	Index = INDEX_NONE;
	return false;
}

inline UC::FString UC::FString::LeftChop(int32 Count) const
{
	const int32 Length = Len();
	return FString(std::clamp(Length - Count, 0, Length), **this);
}

inline UC::FString UC::FString::RightChop(int32 Count) const
{
	const int32 Length = Len();
	const int32 Clamped = std::clamp(Count, 0, Length);
	return FString(Length - Clamped, **this + Clamped);
}

inline void UC::FString::LeftChopInline(int32 Count, bool bAllowShrinking = true)
{
	LeftInline(Len() - Count, bAllowShrinking);
}

inline void UC::FString::RightInline(int32 Count, bool bAllowShrinking = true)
{
	const int32 Length = Len();
	const int32 Clamped = std::clamp(Count, 0, Length);
	if (Clamped < Length)
	{
		RemoveAt(0, Length - Clamped, bAllowShrinking);
	}
}

inline void UC::FString::RightChopInline(int32 Count, bool bAllowShrinking = true)
{
	const int32 Length = Len();
	const int32 Clamped = std::clamp(Count, 0, Length);
	if (Clamped > 0)
	{
		RemoveAt(0, Clamped, bAllowShrinking);
	}
}

inline void UC::FString::MidInline(int32 Start, int32 Count = INT32_MAX, bool bAllowShrinking = true)
{
	if (Count != INT32_MAX && static_cast<int64>(Start) + Count < Len())
	{
		LeftInline(Count + Start, false);
	}

	RightChopInline(Start, bAllowShrinking);
}

inline UC::FString UC::FString::ToUpper() const
{
	FString New(*this);
	New.ToUpperInline();
	return New;
}

inline UC::FString UC::FString::ToLower() const
{
	FString New(*this);
	New.ToLowerInline();
	return New;
}

inline void UC::FString::ToUpperInline()
{
	const int32 Length = Len();
	for (int32 CharIndex = 0; CharIndex < Length; CharIndex++)
	{
		(*this)[CharIndex] = static_cast<wchar_t>(towupper((*this)[CharIndex]));
	}
}

inline void UC::FString::ToLowerInline()
{
	const int32 Length = Len();
	for (int32 CharIndex = 0; CharIndex < Length; CharIndex++)
	{
		(*this)[CharIndex] = static_cast<wchar_t>(towlower((*this)[CharIndex]));
	}
}

inline UC::FString UC::FString::TrimStart() const
{
	FString Result(*this);
	Result.TrimStartInline();
	return Result;
}

inline UC::FString UC::FString::TrimEnd() const
{
	FString Result(*this);
	Result.TrimEndInline();
	return Result;
}

inline UC::FString UC::FString::TrimStartAndEnd() const
{
	FString Result(*this);
	Result.TrimStartAndEndInline();
	return Result;
}

inline void UC::FString::TrimStartInline()
{
	int32 Pos = 0;
	const int32 Length = Len();
	while (Pos < Length && iswspace((*this)[Pos]))
	{
		Pos++;
	}

	if (Pos > 0)
	{
		RemoveAt(0, Pos, true);
	}
}

inline void UC::FString::TrimEndInline()
{
	int32 End = Len();
	while (End > 0 && iswspace((*this)[End - 1]))
	{
		End--;
	}

	LeftInline(End, true);
}

inline void UC::FString::TrimStartAndEndInline()
{
	TrimEndInline();
	TrimStartInline();
}

inline UC::FString UC::FString::Replace(const wchar_t* From, const wchar_t* To, ESearchCase SearchCase = ESearchCase::IgnoreCase) const
{
	if (IsEmpty() || !From || !*From)
	{
		return *this;
	}

	FString Result;
	const wchar_t* Travel = **this;
	const size_t FromLength = wcslen(From);

	while (true)
	{
		const wchar_t* FromLocation = UnrealStringPrivate::Strstr(Travel, From, SearchCase);
		if (!FromLocation)
		{
			break;
		}

		const int32 NumCharsToCopy = static_cast<int32>(FromLocation - Travel);
		if (NumCharsToCopy > 0)
		{
			Result.Append(Travel, NumCharsToCopy);
		}

		Result += To;
		Travel = FromLocation + FromLength;
	}

	Result += Travel;
	return Result;
}

inline UC::int32 UC::FString::ReplaceInline(const wchar_t* SearchText, const wchar_t* ReplacementText, ESearchCase SearchCase = ESearchCase::IgnoreCase)
{
	int32 ReplacementCount = 0;
	if (IsEmpty() || !SearchText || !*SearchText)
	{
		return ReplacementCount;
	}

	const size_t SearchTextLength = wcslen(SearchText);
	const wchar_t* Travel = **this;
	while (const wchar_t* FromLocation = UnrealStringPrivate::Strstr(Travel, SearchText, SearchCase))
	{
		ReplacementCount++;
		Travel = FromLocation + SearchTextLength;
	}

	if (ReplacementCount > 0)
	{
		*this = Replace(SearchText, ReplacementText, SearchCase);
	}

	return ReplacementCount;
}

inline bool UC::FString::Split(const FString& InS, FString* LeftS, FString* RightS, ESearchCase SearchCase = ESearchCase::IgnoreCase, ESearchDir SearchDir = ESearchDir::FromStart) const
{
	const int32 InPos = Find(InS, SearchCase, SearchDir);
	if (InPos < 0)
	{
		return false;
	}

	FString LeftPart = Left(InPos);
	FString RightPart = Mid(InPos + InS.Len());

	if (LeftS)
	{
		*LeftS = std::move(LeftPart);
	}

	if (RightS)
	{
		*RightS = std::move(RightPart);
	}

	return true;
}

inline UC::int32 UC::FString::ParseIntoArray(TArray<FString>& OutArray, const wchar_t* pchDelim, bool InCullEmpty = true) const
{
	OutArray.Reset();

	const wchar_t* Start = **this;
	const int32 DelimLength = pchDelim ? static_cast<int32>(wcslen(pchDelim)) : 0;
	if (*Start != L'\0' && DelimLength)
	{
		while (const wchar_t* At = wcsstr(Start, pchDelim))
		{
			if (!InCullEmpty || At - Start)
			{
				OutArray.Add(FString(static_cast<int32>(At - Start), Start));
			}

			Start = At + DelimLength;
		}

		if (!InCullEmpty || *Start)
		{
			OutArray.Add(FString(Start));
		}
	}

	return OutArray.Num();
}

inline bool UC::FString::IsNumeric() const
{
	if (IsEmpty())
	{
		return false;
	}

	return UnrealStringPrivate::IsNumeric(**this);
}

inline UC::FString& UC::FString::AppendChar(wchar_t InChar)
{
	if (InChar != 0)
	{
		const wchar_t Str[2] = { InChar, 0 };
		*this += Str;
	}

	return *this;
}

inline UC::FString& UC::FString::Append(const wchar_t* Text, int32 Count)
{
	if (Text && Count > 0)
	{
		*this += FString(Count, Text);
	}

	return *this;
}

inline UC::FString& UC::FString::Append(const FString& Text)
{
	return *this += Text;
}

inline void UC::FString::Reverse()
{
	const int32 Length = Len();
	for (int32 Index = 0; Index < Length / 2; Index++)
	{
		std::swap((*this)[Index], (*this)[Length - 1 - Index]);
	}
}

inline UC::FString UC::FString::FromInt(int32 Num)
{
	return Printf(L"%d", Num);
}

inline UC::FString UC::FString::FormatAsNumber(int32 InNumber)
{
	FString Number = FString::FromInt(InNumber), Result;

	int32 dec = 0;
	for (int32 x = Number.Len() - 1; x > -1; --x)
	{
		Result += Number.Mid(x, 1);

		dec++;
		if (dec == 3 && x > 0)
		{
			Result += L",";
			dec = 0;
		}
	}

	Result.Reverse();
	return Result;
}

inline UC::FString UC::FString::Chr(wchar_t Ch)
{
	const wchar_t Str[2] = { Ch, 0 };
	return FString(Str);
}

namespace FCrc
{
	struct FCRCTable
	{
		uint32 Values[256];

		constexpr FCRCTable()
			: Values()
		{
			for (uint32 iCRC = 0; iCRC < 256; iCRC++)
			{
				uint32 c = iCRC << 24;
				for (uint32 j = 8; j != 0; j--)
				{
					c = c & 0x80000000 ? (c << 1) ^ 0x04c11db7 : (c << 1);
				}
				Values[iCRC] = c;
			}
		}
	};

	inline constexpr FCRCTable CRCTable_DEPRECATED;

	inline uint32 Strihash_DEPRECATED(const wchar_t* Data)
	{
		uint32 Hash = 0;
		while (*Data)
		{
			wchar_t Ch = *Data++;
			Ch = (Ch >= L'a' && Ch <= L'z') ? Ch - (L'a' - L'A') : Ch;
			uint16 Val = static_cast<uint16>(Ch);
			Hash = ((Hash >> 8) & 0x00FFFFFF) ^ CRCTable_DEPRECATED.Values[(Hash ^ Val) & 0x000000FF];
			Val >>= 8;
			Hash = ((Hash >> 8) & 0x00FFFFFF) ^ CRCTable_DEPRECATED.Values[(Hash ^ Val) & 0x000000FF];
		}
		return Hash;
	}
}

namespace UC
{
	inline uint32 GetTypeHash(const FString& S)
	{
		return FCrc::Strihash_DEPRECATED(*S);
	}
}
