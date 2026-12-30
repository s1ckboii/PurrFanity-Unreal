#include "Modules/ModuleManager.h"
#include "ProfanityBuilt.h"

#if WITH_EDITOR
#include "GameDelegates.h"
#include "ProfanityProfile.h"
#include "PurrFanitySettings.h"
#endif

DEFINE_LOG_CATEGORY(LogPurrFanity);

class FPurrFanityModule : public IModuleInterface
{
public:
	virtual void StartupModule() override
	{
#if WITH_EDITOR
		CookHandle = FGameDelegates::Get().GetModifyCookDelegate().AddRaw(this, &FPurrFanityModule::AddProfilesToCook);
#endif
	}

	virtual void ShutdownModule() override
	{
#if WITH_EDITOR
		FGameDelegates::Get().GetModifyCookDelegate().Remove(CookHandle);
#endif
	}

private:
#if WITH_EDITOR
	FDelegateHandle CookHandle;

	// Profiles in Project Settings are only soft references, so they're added to the cook here
	void AddProfilesToCook(TConstArrayView<const ITargetPlatform*>, TArray<FName>& PackagesToCook, TArray<FName>&)
	{
		const UPurrFanitySettings* Settings = GetDefault<UPurrFanitySettings>();
		AddPackage(Settings->DefaultProfile.ToSoftObjectPath(), PackagesToCook);

		for (const TPair<FName, TSoftObjectPtr<UProfanityProfile>>& Pair : Settings->Profiles)
			AddPackage(Pair.Value.ToSoftObjectPath(), PackagesToCook);
	}

	static void AddPackage(const FSoftObjectPath& Path, TArray<FName>& Packages)
	{
		if (!Path.IsNull())
			Packages.AddUnique(Path.GetLongPackageFName());
	}
#endif
};

IMPLEMENT_MODULE(FPurrFanityModule, PurrFanity)
