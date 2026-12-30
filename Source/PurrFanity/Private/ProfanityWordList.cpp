#include "ProfanityWordList.h"
#include "ProfanityBuilt.h"

int32 UProfanityWordList::ChangeCount = 0;

void UProfanityWordList::SetWords(const FString& Text, int32 ListCategory)
{
	Words = Text;
	Category = ListCategory;
	ChangeCount++;
}

TArray<FString> UProfanityWordList::GetFallbackOptions() const
{
	TArray<FString> Options = BuiltInLists::Codes(false);
	Options.Insert(FString(), 0);
	return Options;
}

#if WITH_EDITOR
void UProfanityWordList::PostEditChangeProperty(FPropertyChangedEvent& Event)
{
	Super::PostEditChangeProperty(Event);
	ChangeCount++;
}
#endif
