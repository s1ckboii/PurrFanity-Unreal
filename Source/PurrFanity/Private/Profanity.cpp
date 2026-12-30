#include "Profanity.h"
#include "ProfanityBuilt.h"
#include "ProfanityProfile.h"
#include "PurrFanitySubsystem.h"

namespace
{
	// Filtered text before it's copied out, one per thread like Core's own buffers
	PurrFanity::String& Scratch()
	{
		thread_local PurrFanity::String Buffer;
		return Buffer;
	}

	// Null when it's turned off or there's no engine yet
	TSharedPtr<const FProfanityBuiltFilter> Usable(UProfanityProfile* Profile)
	{
		if (Profile == nullptr)
			Profile = UProfanity::GetDefaultProfile();

		if (Profile == nullptr || !Profile->bEnabled)
			return nullptr;

		return Profile->GetFilter();
	}
}

FString UProfanity::Filter(const FString& Text, UProfanityProfile* Profile, const FString& Language)
{
	FString Filtered;
	TryFilter(Text, Filtered, Profile, Language);
	return Filtered;
}

bool UProfanity::TryFilter(const FString& Text, FString& Filtered, UProfanityProfile* Profile, const FString& Language)
{
	TSharedPtr<const FProfanityBuiltFilter> Built = Usable(Profile);

	if (!Built.IsValid())
	{
		Filtered = Text;
		return true;
	}

	PurrFanity::String& Buffer = Scratch();

	if (!Built->Filter->TryFilter(ProfanityText::View(Text), Buffer, {}, ProfanityText::View(Language)))
	{
		Filtered.Reset();
		return false;
	}

	ProfanityText::Write(Buffer, Filtered);
	return true;
}

bool UProfanity::Contains(const FString& Text, UProfanityProfile* Profile, const FString& Language)
{
	TSharedPtr<const FProfanityBuiltFilter> Built = Usable(Profile);
	return Built.IsValid() && Built->Filter->Contains(ProfanityText::View(Text), ProfanityText::View(Language));
}

bool UProfanity::ContainsCategories(const FString& Text, int32& Categories, UProfanityProfile* Profile, const FString& Language)
{
	Categories = 0;
	TSharedPtr<const FProfanityBuiltFilter> Built = Usable(Profile);

	if (!Built.IsValid())
		return false;

	PurrFanity::ProfanityCategory Found = PurrFanity::ProfanityCategory::None;
	bool bContains = Built->Filter->Contains(ProfanityText::View(Text), Found, ProfanityText::View(Language));
	Categories = static_cast<int32>(static_cast<uint32>(Found));
	return bContains;
}

FProfanityResult UProfanity::Check(const FString& Text, UProfanityProfile* Profile, const FString& Language)
{
	FProfanityResult Result;
	TSharedPtr<const FProfanityBuiltFilter> Built = Usable(Profile);

	if (!Built.IsValid())
	{
		Result.Filtered = Text;
		return Result;
	}

	PurrFanity::ProfanityResult Checked = Built->Filter->Check(ProfanityText::View(Text), {}, ProfanityText::View(Language));
	Result.Filtered = ProfanityText::ToString(Checked.filtered);
	Result.bBlocked = Checked.blocked;
	Result.Categories = static_cast<int32>(static_cast<uint32>(Checked.categories));

	for (const PurrFanity::ProfanityMatch& Match : Checked.matches)
	{
		FProfanityMatch& Added = Result.Matches.AddDefaulted_GetRef();
		Added.Index = Match.index;
		Added.Length = Match.length;
		Added.Word = ProfanityText::ToString(Match.Word());
		Added.Category = static_cast<EProfanityCategory>(static_cast<uint32>(Match.Category()) & 0xFF);
		Added.Language = ProfanityText::ToString(Match.Language());
	}

	return Result;
}

UProfanityProfile* UProfanity::GetDefaultProfile()
{
	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();
	return Subsystem != nullptr ? Subsystem->GetDefaultProfile() : nullptr;
}

void UProfanity::SetDefaultProfile(UProfanityProfile* Profile)
{
	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();

	if (Subsystem != nullptr)
		Subsystem->SetDefaultProfile(Profile);
}

void UProfanity::RegisterProfile(FName Name, UProfanityProfile* Profile)
{
	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();

	if (Subsystem != nullptr)
		Subsystem->RegisterProfile(Name, Profile);
}

bool UProfanity::UnregisterProfile(FName Name)
{
	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();
	return Subsystem != nullptr && Subsystem->UnregisterProfile(Name);
}

UProfanityProfile* UProfanity::GetProfile(FName Name)
{
	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();
	return Subsystem != nullptr ? Subsystem->GetProfile(Name) : nullptr;
}

bool UProfanity::FilterCall(FString& Text, const UObject* Target, const ANSICHAR* Function, FName Profile)
{
	UProfanityProfile* Used = GetProfile(Profile);
	TSharedPtr<const FProfanityBuiltFilter> Built = Usable(Used);

	if (!Built.IsValid())
		return true;

	PurrFanity::String& Buffer = Scratch();

	if (Built->Filter->TryFilter(ProfanityText::View(Text), Buffer))
	{
		if (Buffer != ProfanityText::View(Text))
			ProfanityText::Write(Buffer, Text);

		return true;
	}

	UPurrFanitySubsystem* Subsystem = UPurrFanitySubsystem::Get();

	if (Subsystem != nullptr)
	{
		FProfanityBlockedCall Call;
		Call.Target = const_cast<UObject*>(Target);
		Call.Function = FString(Function);
		Call.Result = Check(Text, Used);
		Subsystem->OnCallBlocked.Broadcast(Call);
	}

	return false;
}
