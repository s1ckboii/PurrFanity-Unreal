#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "HAL/CriticalSection.h"
#include "ProfanityTypes.h"
#include "ProfanityProfile.generated.h"

class UProfanityWordList;
struct FProfanityBuiltFilter;

// What gets filtered and how
UCLASS(BlueprintType)
class PURRFANITY_API UProfanityProfile : public UDataAsset
{
	GENERATED_BODY()

public:
	UProfanityProfile();

	// Off lets all text through unchanged, for things like a streamer mode toggle. Cheap to flip, nothing gets rebuilt
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	bool bEnabled = true;

	// A region (en-GB) also loads the words its language shares
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (GetOptions = "GetLanguageOptions"))
	TArray<FString> Languages;

	// Decides words fine in one loaded language but filtered in another (asz, ass) when the message doesn't tell. Empty filters them
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (GetOptions = "GetFallbackOptions"))
	FString FallbackLanguage = TEXT("en");

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile", meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory"))
	int32 Categories = -1;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	EProfanityAction Action = EProfanityAction::Mask;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Profile")
	TArray<FProfanityCategoryAction> CategoryActions;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mask")
	EProfanityMaskStyle MaskStyle = EProfanityMaskStyle::All;

	// Only its first character is used
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mask")
	FString MaskCharacter = TEXT("*");

	// The characters the Symbols style cycles through
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Mask")
	FString MaskSymbols = TEXT("@#$%&!");

	// Your own words for Replace Silly. A language left out uses its built-in silly words
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Silly Words")
	TArray<FProfanitySillyWords> CustomSillyWords;

	// Sees through tricks like sh1t, shiiit and s h i t
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words")
	bool bDetectEvasion = true;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words")
	TArray<TObjectPtr<UProfanityWordList>> CustomLists;

	// Words and phrases that are always fine, like homo sapiens
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Words")
	TArray<FString> AllowedWords;

	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void SetEnabled(bool bOn);

	// Loads the word lists now instead of on first use, for example on a loading screen
	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void Rebuild();

	// Call after changing settings from C++, the next filter call rebuilds
	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void Invalidate();

	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void SetCategoryAction(UPARAM(meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory")) int32 ForCategories, EProfanityAction NewAction);

	// Your own silly words for one language, or every language with none. Empty goes back to the built-in ones
	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void SetSillyWords(const FString& Language, const TArray<FString>& Words);

	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void AddWordList(UProfanityWordList* List);

	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	bool RemoveWordList(UProfanityWordList* List);

	UFUNCTION(BlueprintCallable, Category = "PurrFanity")
	void AllowWord(const FString& Word);

	UFUNCTION()
	TArray<FString> GetLanguageOptions() const;

	UFUNCTION()
	TArray<FString> GetFallbackOptions() const;

#if WITH_EDITOR
	virtual void PostEditChangeProperty(FPropertyChangedEvent& Event) override;
#endif

	// Built on first use and after every change. Kept alive by the caller while filtering
	TSharedPtr<const FProfanityBuiltFilter> GetFilter();

private:
	FCriticalSection BuildLock;
	TSharedPtr<const FProfanityBuiltFilter> Built;
	int32 BuiltVersion = -1;

	TSharedPtr<const FProfanityBuiltFilter> Build() const;
};
