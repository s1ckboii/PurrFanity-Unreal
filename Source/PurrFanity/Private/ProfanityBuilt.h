#pragma once

#include "CoreMinimal.h"

THIRD_PARTY_INCLUDES_START
#include "PurrFanity.h"
THIRD_PARTY_INCLUDES_END

DECLARE_LOG_CATEGORY_EXTERN(LogPurrFanity, Log, All);

// A profile's loaded words and its filter
struct FProfanityBuiltFilter
{
	PurrFanity::ProfanityDictionary Dictionary;
	TUniquePtr<PurrFanity::ProfanityFilter> Filter;
};

// Core works on UTF-16 like FString, so text is read in place
namespace ProfanityText
{
	static_assert(sizeof(TCHAR) == sizeof(char16_t), "PurrFanity reads text as UTF-16");

	inline PurrFanity::StringView View(const FString& Text)
	{
		return PurrFanity::StringView(reinterpret_cast<const char16_t*>(*Text), Text.Len());
	}

	inline PurrFanity::String Copy(const FString& Text)
	{
		return PurrFanity::String(View(Text));
	}

	// Reuses To's memory. One more character for the terminating zero, so appending never grows it again
	inline void Write(const PurrFanity::String& From, FString& To)
	{
		int32 Length = static_cast<int32>(From.size());

		if (Length == 0)
		{
			To.Reset();
			return;
		}

		To.Reset(Length + 1);
		To.AppendChars(reinterpret_cast<const TCHAR*>(From.data()), Length);
	}

	inline FString ToString(const PurrFanity::String& From)
	{
		FString To;
		Write(From, To);
		return To;
	}
}

// The word lists from Core, and your own in <Project>/PurrFanity/WordLists
namespace BuiltInLists
{
	// Your own file wins over the built-in one with the same path
	bool Read(const PurrFanity::String& Path, PurrFanity::String& Text);

	// Regions with the languages that have none (en-GB, de), or only languages (en, de)
	TArray<FString> Codes(bool bRegions);
}
