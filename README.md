# PurrFanity for Unreal

A free, easy to use profanity filter for Unreal Engine 5.4+, made for [PurrNet](https://purrnet.dev/) and usable in any project. Also for Unity: [PurrFanity-Unity](https://github.com/s1ckboii/PurrFanity-Unity), and Godot: [PurrFanity-Godot](https://github.com/s1ckboii/PurrFanity-Godot).

```cpp
#include "Profanity.h"

FString Clean = UProfanity::Filter(TEXT("what the hell"));   // "what the ****"
```

- **Pick what gets filtered.** Words are split into categories: mild swearing, strong swearing, sexual, insults, racism, phobic and ableism. A game for a younger audience ticks everything, another only ticks the slurs.
- **Pick what happens.** Mask with asterisks, swap for a similar clean word, swap for a silly word, or block the whole message. Each category can have its own action.
- **One line in a function.** `PURR_FILTER(Message);` at the top of a Server RPC filters the message, or skips the call when it's blocked.
- **Hard to dodge.** Sees through `sh1t`, `$hit`, `fvck`, `shìt`, `shiit`, `fa4g`, `fu|ck`, `f|_|ck`, `ꜰᴜᴄᴋ`, `btch`, `s h i t`, `fu ck` and `5_h1__t`, without flagging `class`, `assassin` or `Scunthorpe`.
- **Several languages at once.** Mixed messages just work, and a word that's fine in one language but filtered in another is read in the language of the words around it.
- **Your own words**, and your own languages, as plain text.
- **C++ and Blueprints.** Every call is a Blueprint node too.

It's the same filter and word lists as the Unity and Godot versions, from [PurrFanity Core](https://github.com/s1ckboii/PurrFanity-Core), in C++.

## Languages

| Language | Code | Regions |
|---|---|---|
| English | `en` | `en-US`, `en-GB`, `en-AU` |
| Hungarian | `hu` | - |
| German | `de` | - |
| Spanish | `es` | `es-ES` |
| Finnish (in progress) | `fi` | - |

New profiles load all of them except Finnish. Some words depend on where the player is from: `bloody` is swearing in the UK and Australia but ordinary in the US. A region also loads the words its whole language shares, so `en-US` still filters all English swearing and only leaves out words that are fine there.

Anywhere else a language is asked for (sender language, Fallback Language, Custom Silly Words, Word Lists), a region counts as its language: `en-GB` reads as `en`.

## Installation

Needs a C++ project, since the plugin is built with it. A Blueprint-only project becomes one by adding any C++ class (**Tools > New C++ Class**).

1. Put this repository in your project's `Plugins` folder, as `Plugins/PurrFanity`: clone it there, or download the ZIP and unpack it there.
2. Build the project, or open it and let Unreal build it. The first build downloads [PurrFanity Core](https://github.com/s1ckboii/PurrFanity-Core), the filter and the word lists, into `Plugins/PurrFanity/Core`.

When an update of the plugin needs a newer Core, the next build downloads it. Core is part of your project from then on, so packaging and other people working on the project don't download anything.

Packaged games get the word lists and the profiles set in Project Settings without anything to set up.

## Filtering text

```cpp
#include "Profanity.h"

// filtered text, empty if the message is blocked
FString Clean = UProfanity::Filter(Message);

// false if the message is blocked
FString Filtered;
if (!UProfanity::TryFilter(Message, Filtered))
    ShowWarning(TEXT("Please keep it friendly."));

// just checking, for example a player name field
bool bBad = UProfanity::Contains(PlayerName);

int32 Categories;
bool bBad2 = UProfanity::ContainsCategories(PlayerName, Categories);

// everything: filtered text, blocked or not, and each match with its position and category
FProfanityResult Result = UProfanity::Check(Message);
```

`TryFilter` reuses the memory of the string it writes into, so a string you keep allocates nothing once it has grown. `Check` returns `Filtered`, `bBlocked`, `Categories`, and `Matches` with `Word`, `Index`, `Length`, `Category` and `Language` for each.

In Blueprints the same calls are under **PurrFanity**.

Every call takes an optional profile and the sender's language. Without a profile, the default one is used. The language only matters with more than one loaded, see [Several languages](#several-languages).

## Profiles

A profile decides what is filtered and how. Make one with **Content Browser > Add > Miscellaneous > Data Asset > ProfanityProfile**.

| Setting | What it does |
|---|---|
| Enabled | Off lets all text through unchanged |
| Languages | Which languages to load. A region also loads the words its language shares |
| Fallback Language | Settles a word that's fine in one loaded language and filtered in another when nothing else does, see [Several languages](#several-languages) |
| Categories | Which kinds of words are filtered |
| Action | What happens to a filtered word |
| Category Actions | A different action for some categories, for example mask swearing but block slurs |
| Mask Style | How masked words look, see below |
| Mask Character | The character used by Mask |
| Mask Symbols | The characters the Symbols style cycles through |
| Custom Silly Words | Your own words for Replace Silly, for every language or for one |
| Detect Evasion | See through the tricks in [What gets caught](#what-gets-caught) |
| Custom Lists | Your own word lists |
| Allowed Words | Words that are always fine, and phrases that are fine together |

The default profile is set in **Project Settings > Plugins > PurrFanity**, else a built-in one masks every category in the default languages. Code can set it too:

```cpp
UProfanity::SetDefaultProfile(MyProfile);
```

Other profiles are found by name: `UProfanity::GetProfile(TEXT("streamer"))` returns one registered with `UProfanity::RegisterProfile(TEXT("streamer"), Profile)`, or the one named `streamer` in Project Settings' Profiles.

A profile loads its word lists the first time it's used, and again after a change in the editor. After changing a profile's settings from C++, call `Invalidate()`. Its own calls, like `SetCategoryAction` and `AllowWord`, do that already. To load ahead of time, for example on a loading screen, call `Rebuild()`.

### Actions

| Action | `what the hell` becomes |
|---|---|
| `Mask` | `what the ****` |
| `ReplaceSimilar` | `what the heck` |
| `ReplaceSilly` | `what the meow` |
| `Block` | the message is rejected |

`ReplaceSimilar` uses the replacements written in the word list, and a silly word for words that have none. Give a category its own action if you'd rather mask those. Replacements keep the casing of what the player typed: `DAMNED` becomes `DARNED`.

### Mask styles

| Mask Style | `fuck` becomes |
|---|---|
| `All` | `****` |
| `Vowels` | `f*ck` |
| `KeepFirst` | `f***` |
| `KeepEnds` | `f**k` |
| `Symbols` | `@#$%` |

`Vowels` also hides digits and symbols standing in for letters: `sh1t` becomes `sh*t`. A word with nothing left to hide, like `fvck`, falls back to `KeepEnds`.

### Silly words

Silly words are picked in the filtered word's language: `what the meow`, `qué minino`, `ezt a cica`. Each built-in language has its own in `silly.txt`. Your own go in the profile's Custom Silly Words, or from code:

```cpp
Profile->SetSillyWords(TEXT(""), { TEXT("bonk"), TEXT("beep") });                       // every language
Profile->SetSillyWords(TEXT("es"), { TEXT("miau"), TEXT("minino"), TEXT("gatito") });   // only Spanish words
```

For a word, its language's own silly words come first, then the ones for every language, then its `silly.txt`.

## PURR_FILTER

Put `PURR_FILTER` at the top of a function that returns `void` and it filters a text parameter in place:

```cpp
void AMyPlayerController::ServerSay_Implementation(const FString& Message)
{
    PURR_FILTER(Message);

    // Message is filtered here
}
```

When the text is blocked the function returns right there, and `OnCallBlocked` is raised so you can tell the player:

```cpp
UPurrFanitySubsystem::Get()->OnCallBlocked.AddDynamic(this, &AMyGameMode::HandleBlocked);

void AMyGameMode::HandleBlocked(const FProfanityBlockedCall& Call)
{
    UE_LOG(LogTemp, Log, TEXT("%s was blocked"), *Call.Function);
}
```

In Blueprints, **Get PurrFanity Subsystem** and bind to **On Call Blocked**. `Call.Target` is the object the function was called on, `Call.Result` what the filter found.

`PURR_FILTER_PROFILE(Message, TEXT("strict"))` uses a profile by name, see [Profiles](#profiles). Filter one parameter per line, the first blocked one ends the call. In a static function, or one that returns a value, call what the macro calls:

```cpp
if (!UProfanity::FilterCall(Message, nullptr, __FUNCTION__))
    return false;
```

The parameter is changed in place, also when it's a `const FString&` like in RPCs, so use it on parameters, not on a `const FString` of your own.

## Multiplayer

Filter where a message is received, so a modified client can't skip it. With a Server RPC that's its `_Implementation`, as in the example above:

```cpp
UFUNCTION(Server, Reliable)
void ServerSay(const FString& Message);

void AMyPlayerController::ServerSay_Implementation(const FString& Message)
{
    PURR_FILTER(Message);
    BroadcastChat(Message);
}
```

### Streamer mode

Filtering only some players want, like a streamer mode, happens on each player's own machine. Make a profile for it, add it to Project Settings' Profiles as `streamer`, filter where messages arrive with it, and switch it with the player's setting:

```cpp
UProfanity::GetProfile(TEXT("streamer"))->SetEnabled(Settings.bStreamerMode);
```

A profile that's turned off lets text through unchanged, and flipping it costs nothing. Rules every player should get, like blocking slurs, still belong where the message is received.

## Your own words

Make a **ProfanityWordList** data asset, type one entry per line in its Words, and add it to a profile's Custom Lists. A list can have a language, empty filters its words in every message.

```
# comments start with a hash
noob
noob => newcomer, beginner
smurf*
*hax
*cheat*
git gud
```

| Entry | Matches |
|---|---|
| `word` | that whole word only |
| `word => a, b` | same, with replacements for Replace Similar |
| `word*` | words starting with it |
| `*word` | words ending with it |
| `*word*` | words containing it |
| `two words` | the words in sequence |

Write each word once, in plain lowercase. Case, accents, `1337` spelling and stretched letters are handled by the filter.

A whole language of your own goes in `<Project>/PurrFanity/WordLists/<code>/`, as `.txt` files in [the word list format](https://github.com/s1ckboii/PurrFanity-Core/blob/release/Documentation~/WordLists.md) with Core's file names (`strong.txt`, `insults.txt`, `allow.txt`...). It shows up in the Languages list like a built-in one, and the plugin adds the files to packaged games. A file with the same path as a built-in one replaces it.

### Words that depend on context

Some listed words are fine in the right company. An allowed entry with several words only lets them through together, in that order:

```
moby dick
homo sapiens
tit for tat
```

`I read Moby Dick` is left alone, `you dick` is still filtered. The built-in English `allow.txt` has a set of these, and a profile's Allowed Words takes them too:

```cpp
Profile->AllowWord(TEXT("hell yeah"));
```

Allowed phrases ignore case, accents and punctuation between the words, but not other spellings: `moby d1ck` is still filtered.

## Several languages

Every loaded language is checked on every message, so mixed messages work as they are:

```
ez egy fucking jó game     ->  ez egy ******* jó game
this game is kurva jó      ->  this game is ***** jó
```

Some words are fine in one language and filtered in another. `asz` is the Hungarian `ász` (ace) typed without its accent, and an English way to dodge `ass`. Those are read in the language of the message:

```
van egy asz a kezemben     ->  van egy asz a kezemben
nice asz lol               ->  nice *** lol
kiss my ász                ->  kiss my ász
```

When the message doesn't tell, like a lone `asz`, the sender's language decides, then the profile's Fallback Language (English by default). Set to none, the word is filtered. Pass the sender's language when you have it, for example the language their game is set to:

```cpp
FString Clean = UProfanity::Filter(Message, nullptr, Sender.Language);   // "en", "hu", "en-US" reads as en
```

A word listed in more than one language takes Replace Similar's replacement from the language it's used in, then the sender's, then English, then the first language loaded:

```
eres una idiota            ->  eres una papanatas
idióta vagy                ->  buta vagy
```

How it decides is in [WordLists.md](https://github.com/s1ckboii/PurrFanity-Core/blob/release/Documentation~/WordLists.md#several-languages).

## What gets caught

- **Whole words.** A listed word matches on its own, which keeps `class`, `assassin` and `Scunthorpe` clean. Wildcards (`word*`) match inside other words, so they're for stems that don't show up in ordinary words.
- **Look-alikes.** Digits and symbols (`sh1t`, `$hit`, `a$$`), letters from other alphabets (`ꜰᴜᴄᴋ`, `ƒuck`), accents (`shìt`), symbols drawn as a letter (`f|_|ck`) or stuck in between (`fu|ck`), and letters typed three or more times (`shiiit`).
- **Left out vowels**, on words of five letters or more with at least four typed: `btch` is caught, `cnt` isn't, it's short for count.
- **Split words.** `s h i t` and `s.h.i.t` are caught. A word split into pieces (`fu ck`, `f u ck`) is caught when no piece is a common or filtered word on its own, so `pen is` stays clean. Up to four pieces join, three or four only with a piece of one or two letters.
- **Glued words**, like player names. Strong words are caught anywhere (`xXbitchXx`, `ShitLord99`), words that are also part of ordinary words only on their own: `dick` in `Dickens`, `ass` in `class`. So `BigDick420` gets through.
- **Real words that look stretched**, like `Shiite` or `assess`, are in `allow.txt`.

With Detect Evasion off, only words typed as listed are caught, case and accents aside. The built-in lists are a starting point: some entries are ordinary words somewhere, which Allowed Words lets through. The filter reads words, not intent, so it can't tell an insult from the same word used innocently beyond allowed phrases.

## Adding a language

The built-in lists live in [PurrFanity Core](https://github.com/s1ckboii/PurrFanity-Core), so a language added there works in every engine. Copy the `en` folder in `Runtime/Resources/PurrFanity/WordLists/`, rename it to the language code, delete its `regions.txt`, replace the words, try them with a [language folder of your own](#your-own-words), and open a pull request against Core's `dev`. The files are described in [WordLists.md](https://github.com/s1ckboii/PurrFanity-Core/blob/release/Documentation~/WordLists.md), regions in [Regions](https://github.com/s1ckboii/PurrFanity-Core/blob/release/Documentation~/WordLists.md#regions).

## Performance

| Call | Clean | `BITCH` | 3 matches | Blocked |
|---|---|---|---|---|
| `Filter` | 11.30 µs | 1.23 µs | 18.25 µs | 1.12 µs |
| `TryFilter` | 11.70 µs | 1.16 µs | 17.88 µs | 1.09 µs |
| `Contains` | 11.46 µs | 1.08 µs | 6.35 µs | 1.08 µs |
| `ContainsCategories` | 11.37 µs | 1.07 µs | 17.28 µs | 1.11 µs |
| `Check` | 11.92 µs | 1.43 µs | 18.88 µs | 1.35 µs |

Clean is `gg well played everyone, see you next round`, 3 matches is `this fucking game is shit and you are a bitch lol`. Time per call, measured in the Unreal Engine 5.9 editor with every built-in language loaded. `Contains` stops at the first match.

- Loading every built-in language takes about 12 ms, once.
- After loading, filtering is safe from any thread.

## Working on the plugin

`Core` is downloaded by `PurrFanity.Build.cs` and not in the repository. It comes from the branch the plugin is on: a clone on `dev` gets Core's `dev`, anything else gets `release`. It's downloaded again when the plugin switches branch, or when `CoreRequired` in `PurrFanity.Build.cs`, the oldest Core version this plugin works with, goes up. Delete the `Core` folder to download it again anyway.

To build against a PurrFanity-Core folder on your machine instead, set the `PURRFANITY_CORE` environment variable to it, then restart your IDE or the editor so the build sees it. Every build then copies what changed from there.

## Changelog

What changed in each version is in [CHANGELOG.md](CHANGELOG.md).

## Credits

The word list contributors are in [Core's credits](https://github.com/s1ckboii/PurrFanity-Core/blob/release/CREDITS.md).

## License

MIT, see [LICENSE.md](LICENSE.md).
