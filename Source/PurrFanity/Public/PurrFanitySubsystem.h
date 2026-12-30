#pragma once

#include "CoreMinimal.h"
#include "Subsystems/EngineSubsystem.h"
#include "ProfanityTypes.h"
#include "PurrFanitySubsystem.generated.h"

class UProfanityProfile;

// Holds the default and named profiles, and tells when a PURR_FILTER call is blocked
UCLASS()
class PURRFANITY_API UPurrFanitySubsystem : public UEngineSubsystem
{
	GENERATED_BODY()

public:
	// Null before the engine is up
	static UPurrFanitySubsystem* Get();

	// Raised when a PURR_FILTER call is skipped because its text was blocked
	UPROPERTY(BlueprintAssignable, Category = "PurrFanity")
	FProfanityCallBlocked OnCallBlocked;

	UProfanityProfile* GetDefaultProfile();
	void SetDefaultProfile(UProfanityProfile* Profile);

	void RegisterProfile(FName Name, UProfanityProfile* Profile);
	bool UnregisterProfile(FName Name);
	UProfanityProfile* GetProfile(FName Name);

private:
	UPROPERTY()
	TObjectPtr<UProfanityProfile> DefaultProfile;

	UPROPERTY()
	TMap<FName, TObjectPtr<UProfanityProfile>> Profiles;
};
