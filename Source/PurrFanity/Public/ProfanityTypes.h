#pragma once

#include "CoreMinimal.h"
#include "ProfanityTypes.generated.h"

UENUM(BlueprintType, meta = (Bitflags, UseEnumValuesAsMaskValuesInEditor = "true"))
enum class EProfanityCategory : uint8
{
	None = 0 UMETA(Hidden),
	Mild = 1 << 0,
	Strong = 1 << 1,
	Sexual = 1 << 2,
	Insults = 1 << 3,
	Racism = 1 << 4,
	Phobic = 1 << 5,
	Ableism = 1 << 6,
	Custom = 1 << 7
};
ENUM_CLASS_FLAGS(EProfanityCategory);

UENUM(BlueprintType)
enum class EProfanityAction : uint8
{
	Mask,
	ReplaceSimilar,
	ReplaceSilly,
	Block
};

// How masked words look: ****, f*ck, f***, f**k or @#$%
UENUM(BlueprintType)
enum class EProfanityMaskStyle : uint8
{
	All,
	Vowels,
	KeepFirst,
	KeepEnds,
	Symbols
};

USTRUCT(BlueprintType)
struct PURRFANITY_API FProfanityMatch
{
	GENERATED_BODY()

	// Where it starts in the text
	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	int32 Index = 0;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	int32 Length = 0;

	// The listed word it was read as
	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	FString Word;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	EProfanityCategory Category = EProfanityCategory::None;

	// The language it was listed in, empty for lists without one
	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	FString Language;
};

USTRUCT(BlueprintType)
struct PURRFANITY_API FProfanityResult
{
	GENERATED_BODY()

	// Empty when blocked
	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	FString Filtered;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	bool bBlocked = false;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity", meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory"))
	int32 Categories = 0;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	TArray<FProfanityMatch> Matches;

	bool HasProfanity() const { return Matches.Num() > 0; }
};

// Categories with their own action, like blocking slurs
USTRUCT(BlueprintType)
struct PURRFANITY_API FProfanityCategoryAction
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PurrFanity", meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory"))
	int32 Categories = static_cast<int32>(EProfanityCategory::Racism);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PurrFanity")
	EProfanityAction Action = EProfanityAction::Block;
};

// Your own words for Replace Silly, for one language or every language when it's empty
USTRUCT(BlueprintType)
struct PURRFANITY_API FProfanitySillyWords
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PurrFanity", meta = (GetOptions = "GetFallbackOptions"))
	FString Language;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "PurrFanity")
	TArray<FString> Words;
};

// A PURR_FILTER call that was skipped because its text was blocked
USTRUCT(BlueprintType)
struct PURRFANITY_API FProfanityBlockedCall
{
	GENERATED_BODY()

	// The object the function was called on, null outside of UObjects
	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	TObjectPtr<UObject> Target = nullptr;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	FString Function;

	UPROPERTY(BlueprintReadOnly, Category = "PurrFanity")
	FProfanityResult Result;
};

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FProfanityCallBlocked, const FProfanityBlockedCall&, Call);
