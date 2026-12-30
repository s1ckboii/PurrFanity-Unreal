#pragma once

#include "CoreMinimal.h"
#include "Kismet/BlueprintFunctionLibrary.h"
#include "ProfanityTypes.h"
#include "Profanity.generated.h"

class UProfanityProfile;

// Filters text with the default profile, or one you pass in. Language is the sender's, empty when unknown
UCLASS()
class PURRFANITY_API UProfanity : public UBlueprintFunctionLibrary
{
	GENERATED_BODY()

public:
	// Filtered text, empty when blocked
	UFUNCTION(BlueprintCallable, Category = "PurrFanity", meta = (AdvancedDisplay = "Profile,Language"))
	static FString Filter(const FString& Text, UProfanityProfile* Profile = nullptr, const FString& Language = TEXT(""));

	// False when blocked, Filtered is left empty. Reuses Filtered's memory, so a string you keep allocates nothing once it's grown
	UFUNCTION(BlueprintCallable, Category = "PurrFanity", meta = (AdvancedDisplay = "Profile,Language"))
	static bool TryFilter(const FString& Text, FString& Filtered, UProfanityProfile* Profile = nullptr, const FString& Language = TEXT(""));

	// True when the text has anything that gets filtered
	UFUNCTION(BlueprintCallable, Category = "PurrFanity", meta = (AdvancedDisplay = "Profile,Language"))
	static bool Contains(const FString& Text, UProfanityProfile* Profile = nullptr, const FString& Language = TEXT(""));

	// Contains, and which kinds of words it has
	UFUNCTION(BlueprintCallable, Category = "PurrFanity", meta = (AdvancedDisplay = "Profile,Language"))
	static bool ContainsCategories(const FString& Text, UPARAM(meta = (Bitmask, BitmaskEnum = "/Script/PurrFanity.EProfanityCategory")) int32& Categories, UProfanityProfile* Profile = nullptr, const FString& Language = TEXT(""));

	// The filtered text, whether it's blocked, and every match
	UFUNCTION(BlueprintCallable, Category = "PurrFanity", meta = (AdvancedDisplay = "Profile,Language"))
	static FProfanityResult Check(const FString& Text, UProfanityProfile* Profile = nullptr, const FString& Language = TEXT(""));

	// The one from Project Settings, else a built-in one that masks every category in the default languages
	UFUNCTION(BlueprintCallable, Category = "PurrFanity|Profiles")
	static UProfanityProfile* GetDefaultProfile();

	UFUNCTION(BlueprintCallable, Category = "PurrFanity|Profiles")
	static void SetDefaultProfile(UProfanityProfile* Profile);

	UFUNCTION(BlueprintCallable, Category = "PurrFanity|Profiles")
	static void RegisterProfile(FName Name, UProfanityProfile* Profile);

	UFUNCTION(BlueprintCallable, Category = "PurrFanity|Profiles")
	static bool UnregisterProfile(FName Name);

	// A registered one, or one from Project Settings' Profiles. Falls back to the default profile
	UFUNCTION(BlueprintCallable, Category = "PurrFanity|Profiles")
	static UProfanityProfile* GetProfile(FName Name);

	// What PURR_FILTER runs. Filters Text in place, false when it's blocked
	static bool FilterCall(FString& Text, const UObject* Target, const ANSICHAR* Function, FName Profile = NAME_None);
};

inline const UObject* PurrFanityTarget(const UObject* Object)
{
	return Object;
}

inline const UObject* PurrFanityTarget(const void*)
{
	return nullptr;
}

// Filters a text parameter in place at the top of a void function, and returns from it when the text is blocked:
// void AMyPlayerController::ServerSay_Implementation(const FString& Message) { PURR_FILTER(Message); ... }
#define PURR_FILTER(Text) \
	do { if (!UProfanity::FilterCall(const_cast<FString&>(static_cast<const FString&>(Text)), PurrFanityTarget(this), __FUNCTION__)) return; } while (0)

// The same with a profile by name
#define PURR_FILTER_PROFILE(Text, ProfileName) \
	do { if (!UProfanity::FilterCall(const_cast<FString&>(static_cast<const FString&>(Text)), PurrFanityTarget(this), __FUNCTION__, FName(ProfileName))) return; } while (0)
