#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "ProfanityTypes.h"
#include "ProfanityWordList.generated.h"

// Your own words, added to a profile's Custom Lists
UCLASS(BlueprintType)
class PURRFANITY_API UProfanityWordList : public UDataAsset
{
	GENERATED_BODY()

public:
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words", meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory"))
	int32 Category = static_cast<int32>(EProfanityCategory::Custom);

	// One entry per line: word, word => replacement, word*, *word, *word*, two words
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words", meta = (MultiLine = true))
	FString Words;

	// Empty filters its words in every message
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words", meta = (GetOptions = "GetFallbackOptions"))
	FString Language;

	// Fills the list from code, for example with words downloaded at runtime
	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void SetWords(const FString& Text, UPARAM(meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory")) int32 ListCategory = 128);

	UFUNCTION()
	TArray<FString> GetFallbackOptions() const;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

	// Goes up on every change to a list, so profiles know to rebuild
	static int32 ChangeCount;
};
