# Publish Aftermath VI

## Put the repository on GitHub

1. Open this folder in GitHub Desktop as an existing repository.
2. Review the files and make the first commit using your own account.
3. Choose **Publish repository**, name it **aftermath-vi**, and make it public when ready.

Suggested description:

> Enhanced gore for GTA 6 PC port: more blood, dismemberment, weapon-aware injuries and brutal combat. ViceHook / VODKA.

Suggested topics for **About > Topics**:

```text
gta6 gta-vi gta6-mod gta6-pc-port aftermath-vi enhanced-gore gore dismemberment
combat-overhaul blood-effects brutal-combat fistfights vicehook vodka larp lmb single-player
```

The README already contains the main search terms. The banner is `assets/aftermath-vi-banner.png`.

## Make the release files

1. Set `VERSION` to the version being released. The first public version is **1.0.0**.
2. Commit the final source changes, then run this in PowerShell from the repository folder:

```powershell
.\scripts\Package.ps1
```

The script builds/tests and creates `dist/AftermathVI-1.0.0/` with:

- **AftermathVI-1.0.0-win64.zip** — the player download: mod, settings, presets and short help.
- **AftermathVI-1.0.0-source.zip** — the matching complete source and build scripts.
- **release-manifest.json** and **SHA256SUMS.txt** — version and file checks.

Always attach **both ZIPs** to the same release so the corresponding GPL source is available beside the binary.
No game files, launchers or separate third-party plugins are included. The script refuses to overwrite an
existing version folder; move the earlier local candidate aside or use `-OutputDirectory` with a fresh folder.
The files in `dist/`, and local build output, do not go into the Git repository.

## Publish version 1.0.0

1. Check the exact player ZIP on your PC and note the gameplay checks you have completed.
2. Push the source commit. Wait for the Windows build check on GitHub.
3. Open **Releases > Draft a new release**. Create tag **v1.0.0** against that source commit.
4. Title it **Aftermath VI 1.0.0 — Gore & Combat Overhaul** and attach all four files above.
5. Leave **pre-release** unchecked. Review, then publish when ready.

Suggested short release text:

> Aftermath VI 1.0.0 adds weapon-aware gore, distance and body-part injuries, blood pools/trails and explosion
> reactions for the GTA 6 PC port. Download the **win64 ZIP**, copy **AftermathVI.asi + AftermathVI.ini** into
> your active mods folder beside ViceHook.dll, enable the mod, and play story mode. Brutal is the default;
> Realistic and Extreme presets are included. Brutal Fistfights VI is an optional separate download.
>
> Requires Windows x64, game build 1.0.2.1 and ViceHook. VODKA is the development setup. Build and automated
> checks pass; the full manual gameplay checklist remains pending. No game files or third-party plugins included.

Update that validation sentence with actual results before publishing. Keep license and upstream credits
with the releases. For later updates, use a new version/tag instead of replacing published files.
