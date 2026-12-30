#include "ProfanityProfile.h"
#include "ProfanityBuilt.h"
#include "ProfanityWordList.h"

namespace
{
	PurrFanity::ProfanityAction ToCore(EProfanityAction Action)
	{
		return static_cast<PurrFanity::ProfanityAction>(Action);
	}

	PurrFanity::ProfanityCategory ToCore(int32 Categories)
	{
		return static_cast<PurrFanity::ProfanityCategory>(static_cast<uint32>(Categories));
	}

	bool SameLanguage(const FString& A, const FString& B)
	{
		return A.TrimStartAndEnd().Equals(B.TrimStartAndEnd(), ESearchCase::IgnoreCase);
	}
}

UProfanityProfile::UProfanityProfile()
{
	Languages = { TEXT("en-US"), TEXT("en-GB"), TEXT("en-AU"), TEXT("hu"), TEXT("de"), TEXT("es-ES") };
}

void UProfanityProfile::SetEnabled(bool bOn)
{
	bEnabled = bOn;
}

void UProfanityProfile::Rebuild()
{
	TSharedPtr<const FProfanityBuiltFilter> Fresh = Build();

	FScopeLock Lock(&BuildLock);
	Built = Fresh;
	BuiltVersion = UProfanityWordList::ChangeCount;
}

void UProfanityProfile::Invalidate()
{
	FScopeLock Lock(&BuildLock);
	Built.Reset();
}

TSharedPtr<const FProfanityBuiltFilter> UProfanityProfile::GetFilter()
{
	FScopeLock Lock(&BuildLock);

	if (!Built.IsValid() || BuiltVersion != UProfanityWordList::ChangeCount)
	{
		Built = Build();
		BuiltVersion = UProfanityWordList::ChangeCount;
	}

	return Built;
}

void UProfanityProfile::SetCategoryAction(int32 ForCategories, EProfanityAction NewAction)
{
	for (FProfanityCategoryAction& Entry : CategoryActions)
	{
		if (Entry.Categories != ForCategories)
			continue;

		Entry.Action = NewAction;
		Invalidate();
		return;
	}

	FProfanityCategoryAction Entry;
	Entry.Categories = ForCategories;
	Entry.Action = NewAction;
	CategoryActions.Add(Entry);
	Invalidate();
}

void UProfanityProfile::SetSillyWords(const FString& Language, const TArray<FString>& Words)
{
	int32 Index = INDEX_NONE;

	for (int32 i = 0; i < CustomSillyWords.Num(); i++)
	{
		if (SameLanguage(CustomSillyWords[i].Language, Language))
		{
			Index = i;
			break;
		}
	}

	if (Words.Num() == 0)
	{
		if (Index != INDEX_NONE)
			CustomSillyWords.RemoveAt(Index);
	}
	else if (Index != INDEX_NONE)
		CustomSillyWords[Index].Words = Words;
	else
	{
		FProfanitySillyWords Set;
		Set.Language = Language.TrimStartAndEnd();
		Set.Words = Words;
		CustomSillyWords.Add(Set);
	}

	Invalidate();
}

void UProfanityProfile::AddWordList(UProfanityWordList* List)
{
	if (List == nullptr || CustomLists.Contains(List))
		return;

	CustomLists.Add(List);
	Invalidate();
}

bool UProfanityProfile::RemoveWordList(UProfanityWordList* List)
{
	if (CustomLists.Remove(List) == 0)
		return false;

	Invalidate();
	return true;
}

void UProfanityProfile::AllowWord(const FString& Word)
{
	if (Word.TrimStartAndEnd().IsEmpty() || AllowedWords.Contains(Word))
		return;

	AllowedWords.Add(Word);
	Invalidate();
}

TArray<FString> UProfanityProfile::GetLanguageOptions() const
{
	return BuiltInLists::Codes(true);
}

TArray<FString> UProfanityProfile::GetFallbackOptions() const
{
	TArray<FString> Options = BuiltInLists::Codes(false);
	Options.Insert(FString(), 0);
	return Options;
}

#if WITH_EDITOR
void UProfanityProfile::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	Invalidate();
}
#endif

TSharedPtr<const FProfanityBuiltFilter> UProfanityProfile::Build() const
{
	TSharedPtr<FProfanityBuiltFilter> Result = MakeShared<FProfanityBuiltFilter>();
	PurrFanity::ProfanityDictionary& Dictionary = Result->Dictionary;

	std::vector<PurrFanity::String> Codes;

	for (const FString& Code : Languages)
		Codes.push_back(ProfanityText::Copy(Code));

	std::vector<PurrFanity::String> Missing = PurrFanity::WordListLoader::Load(Dictionary, Codes, ToCore(Categories), &BuiltInLists::Read);

	for (const PurrFanity::String& Code : Missing)
		UE_LOG(LogPurrFanity, Warning, TEXT("No word lists for language '%s' in %s."), *ProfanityText::ToString(Code), *GetPathName());

	for (const UProfanityWordList* List : CustomLists)
	{
		if (List != nullptr && (Categories & List->Category) != 0)
			PurrFanity::WordListParser::Parse(ProfanityText::View(List->Words), ToCore(List->Category), Dictionary, ProfanityText::View(List->Language));
	}

	for (const FString& Word : AllowedWords)
		Dictionary.Allow(ProfanityText::View(Word));

	PurrFanity::ProfanityFilterSettings Settings;
	Settings.action = ToCore(Action);
	Settings.maskStyle = static_cast<PurrFanity::MaskStyle>(MaskStyle);
	Settings.detectEvasion = bDetectEvasion;
	Settings.fallbackLanguage = ProfanityText::Copy(FallbackLanguage);

	if (!MaskCharacter.IsEmpty())
		Settings.maskCharacter = static_cast<char16_t>(MaskCharacter[0]);

	if (!MaskSymbols.IsEmpty())
		Settings.maskSymbols = ProfanityText::Copy(MaskSymbols);

	for (const FProfanitySillyWords& Set : CustomSillyWords)
	{
		if (Set.Words.Num() == 0)
			continue;

		std::vector<PurrFanity::String> Words;

		for (const FString& Word : Set.Words)
			Words.push_back(ProfanityText::Copy(Word));

		Settings.SetSillyWords(ProfanityText::View(Set.Language), Words);
	}

	// One action per single category, like the C# profiles
	for (const FProfanityCategoryAction& Entry : CategoryActions)
	{
		for (int32 Bit = 0; Bit < 31; Bit++)
		{
			int32 Single = 1 << Bit;

			if ((Entry.Categories & Single) != 0)
				Settings.SetCategoryAction(ToCore(Single), ToCore(Entry.Action));
		}
	}

	Result->Filter = MakeUnique<PurrFanity::ProfanityFilter>(Dictionary, Settings);
	return Result;
}
