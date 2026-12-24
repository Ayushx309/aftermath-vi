# Source and build information

For players, use the installation steps in the main README. This page is for people changing the mod.

## Build

Use Windows x64, Visual Studio 2022 with Desktop development with C++, CMake 3.21+ and PowerShell.
From the source folder, run:

```powershell
.\scripts\Build.ps1
```

This builds `build/Release/AftermathVI.asi` and runs the automated checks. `VERSION` controls the version.
No game files or dependency downloads are needed to compile. The included SDK headers retain their notices.
`src/` contains the mod; `include/` contains its header dependencies; `tests/` contains balance checks.
The internal `overkill` namespace, exported ABI and INI section are retained from the upstream format.

## Settings

Use `config/AftermathVI.ini` as the default reference. All three preset folders contain complete settings.
Close the game before editing. Preserve `[overkill]` in the INI.

- `Preset`: Realistic, Brutal or Extreme.
- `BloodIntensity`: added ground-blood budget; not all native game blood.
- `DismembermentSlowMotionChance=0`: disable the custom cut slowdown.
- `Weapon.<name>`, `WeaponChance.<name>`, `WeaponMinimumHits.<name>`, `WeaponBlood.<name>`: individual weapon settings.
- `DistanceEffects`, `LimbReactions`, `BloodTrails`, `ArmourChecks`: feature switches.

`never` rules remain hard limits. Chances apply after injury/hit gates, then range and preset changes.
Several bullets can count as one detected damage event. Native gun health damage remains unchanged;
severe injuries retain bleed-out behavior. Optional fistfight settings belong to the separate Ridz plugin.

## Limits and verification

Automated checks cover injury buildup, probability/range bounds, headshot gates, own-health accounting,
blood budgets/placement and blast tiers. These do not validate game rendering. Manual coverage of the
renamed release remains pending. NPC/model effects and launcher compatibility are not guaranteed.

Live weapon attribution and blast distances are estimates; explosions need fresh damage flags.
Armour checks approximate torso protection from remaining total armour. Blood uses existing ground effects,
not new body textures or wall decals. Defaults bound tracking to 24 wounded NPCs and 16 refreshed bodies;
pool-growth jobs cap at 32, expire after 12 seconds, and request at most four growth marks per update.
F11 stops this plugin, not separate plugins. Kerosene integration is optional and unverified.
The separate fistfight plugin had a missing-native warning on the development setup; its binary is unchanged.

Before claiming full gameplay validation, check pistol never rules; AR head/limb hits; near/far shotgun
and sniper hits; bleeding with/without a new shot; moving/airborne blood; armour and limb reactions;
direct/partial/outer explosions; player/companion/story protections; every preset; F11; and a busy scene.
Record the exact game, loader, mod version and observed result. Build checks currently pass without warnings.
