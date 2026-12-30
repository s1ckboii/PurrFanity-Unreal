#include "PurrFanitySubsystem.h"
#include "Engine/Engine.h"
#include "ProfanityBuilt.h"
#include "ProfanityProfile.h"
#include "PurrFanitySettings.h"

UPurrFanitySubsystem* UPurrFanitySubsystem::Get()
{
	return GEngine != nullptr ? GEngine->GetEngineSubsystem<UPurrFanitySubsystem>() : nullptr;
}

UProfanityProfile* UPurrFanitySubsystem::GetDefaultProfile()
{
	if (DefaultProfile != nullptr)
		return DefaultProfile;

	const TSoftObjectPtr<UProfanityProfile>& Path = GetDefault<UPurrFanitySettings>()->DefaultProfile;

	if (!Path.IsNull())
	{
		DefaultProfile = Path.LoadSynchronous();

		if (DefaultProfile == nullptr)
			UE_LOG(LogPurrFanity, Warning, TEXT("The default profile %s in Project Settings couldn't be loaded. Using the built-in one instead."), *Path.ToString());
	}

	if (DefaultProfile == nullptr)
		DefaultProfile = NewObject<UProfanityProfile>(this);

	return DefaultProfile;
}

void UPurrFanitySubsystem::SetDefaultProfile(UProfanityProfile* Profile)
{
	DefaultProfile = Profile;
}

void UPurrFanitySubsystem::RegisterProfile(FName Name, UProfanityProfile* Profile)
{
	if (Name.IsNone())
	{
		UE_LOG(LogPurrFanity, Warning, TEXT("A profile needs a name to be registered."));
		return;
	}

	Profiles.Add(Name, Profile);
}

bool UPurrFanitySubsystem::UnregisterProfile(FName Name)
{
	return Profiles.Remove(Name) > 0;
}

UProfanityProfile* UPurrFanitySubsystem::GetProfile(FName Name)
{
	if (Name.IsNone())
		return GetDefaultProfile();

	TObjectPtr<UProfanityProfile>* Registered = Profiles.Find(Name);

	if (Registered != nullptr && *Registered != nullptr)
		return *Registered;

	const TSoftObjectPtr<UProfanityProfile>* Path = GetDefault<UPurrFanitySettings>()->Profiles.Find(Name);
	UProfanityProfile* Profile = Path != nullptr ? Path->LoadSynchronous() : nullptr;

	if (Profile == nullptr)
	{
		UE_LOG(LogPurrFanity, Warning, TEXT("No profile named '%s' is registered or in Project Settings. Using the default profile instead."), *Name.ToString());
		Profile = GetDefaultProfile();
	}

	Profiles.Add(Name, Profile);
	return Profile;
}
