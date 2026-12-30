#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "PurrFanitySettings.generated.h"

class UProfanityProfile;

// Project Settings > Plugins > PurrFanity
UCLASS(Config = Game, DefaultConfig, meta = (DisplayName = "PurrFanity"))
class PURRFANITY_API UPurrFanitySettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	// Used when a call gets no profile. Empty uses a built-in one that masks every category in the default languages
	UPROPERTY(Config, EditAnywhere, Category = "Profiles")
	TSoftObjectPtr<UProfanityProfile> DefaultProfile;

	// Profiles found by name, like "streamer"
	UPROPERTY(Config, EditAnywhere, Category = "Profiles")
	TMap<FName, TSoftObjectPtr<UProfanityProfile>> Profiles;

	virtual FName GetCategoryName() const override;
};
