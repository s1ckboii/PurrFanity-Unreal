# Changelog

## [0.1.0] - 2026-12-30

### Added
- First release for Unreal Engine 5.4+: the PurrFanity filter as a plugin, on [PurrFanity Core](https://github.com/s1ckboii/PurrFanity-Core) 0.4.5, the same filter and word lists as the Unity and Godot versions.
- The plugin downloads Core the first time it builds, and a newer Core when an update needs one.
- Profiles and word lists as data assets, with the default and named profiles in Project Settings.
- `UProfanity` for C++ and Blueprints: `Filter`, `TryFilter`, `Contains`, `ContainsCategories`, `Check`, and the profile calls.
- `PURR_FILTER(Text)` filters a parameter at the top of a function, like a Server RPC, and returns from it when the text is blocked, raising `OnCallBlocked`.
- Your own language folders in `<Project>/PurrFanity/WordLists`, packaged with the game like the built-in lists.
