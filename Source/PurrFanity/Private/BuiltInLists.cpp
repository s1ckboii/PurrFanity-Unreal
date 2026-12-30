#include "ProfanityBuilt.h"
#include "HAL/FileManager.h"
#include "Interfaces/IPluginManager.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"

namespace
{
	FString PluginLists()
	{
		static FString Folder;

		if (Folder.IsEmpty())
		{
			TSharedPtr<IPlugin> Plugin = IPluginManager::Get().FindPlugin(TEXT("PurrFanity"));

			if (Plugin.IsValid())
				Folder = Plugin->GetBaseDir() / TEXT("Core") / TEXT("WordLists");
		}

		return Folder;
	}

	FString ProjectLists()
	{
		return FPaths::ProjectDir() / TEXT("PurrFanity") / TEXT("WordLists");
	}

	bool Load(const FString& File, PurrFanity::String& Text)
	{
		TArray<uint8> Bytes;

		if (!FPaths::FileExists(File) || !FFileHelper::LoadFileToArray(Bytes, *File, FILEREAD_Silent))
			return false;

		int32 Skip = 0;

		if (Bytes.Num() >= 3 && Bytes[0] == 0xEF && Bytes[1] == 0xBB && Bytes[2] == 0xBF)
			Skip = 3;

		FUTF8ToTCHAR Converted(reinterpret_cast<const UTF8CHAR*>(Bytes.GetData() + Skip), Bytes.Num() - Skip);
		Text.assign(reinterpret_cast<const char16_t*>(Converted.Get()), Converted.Length());
		return true;
	}

	void AddFolders(const FString& Folder, TArray<FString>& Folders)
	{
		TArray<FString> Found;
		IFileManager::Get().FindFiles(Found, *(Folder / TEXT("*")), false, true);

		for (const FString& Name : Found)
			Folders.AddUnique(Name);
	}

	bool HasRegions(const FString& Code, const TArray<FString>& Folders)
	{
		if (Code.Contains(TEXT("-")))
			return false;

		for (const FString& Folder : Folders)
		{
			if (Folder.Len() > Code.Len() && Folder[Code.Len()] == TEXT('-') && Folder.StartsWith(Code))
				return true;
		}

		return false;
	}
}

namespace BuiltInLists
{
	bool Read(const PurrFanity::String& Path, PurrFanity::String& Text)
	{
		FString Relative = ProfanityText::ToString(Path) + TEXT(".txt");

		if (Load(ProjectLists() / Relative, Text))
			return true;

		return Load(PluginLists() / Relative, Text);
	}

	TArray<FString> Codes(bool bRegions)
	{
		TArray<FString> Folders;
		AddFolders(PluginLists(), Folders);
		AddFolders(ProjectLists(), Folders);
		Folders.Sort();

		TArray<FString> Result;

		for (const FString& Code : Folders)
		{
			if (bRegions)
			{
				if (!HasRegions(Code, Folders))
					Result.Add(Code);

				continue;
			}

			FString Language;

			if (!Code.Split(TEXT("-"), &Language, nullptr))
				Language = Code;

			Result.AddUnique(Language);
		}

		return Result;
	}
}
