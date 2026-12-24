[CmdletBinding()]
param([string]$OutputDirectory)
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$version = (Get-Content -LiteralPath (Join-Path $repoRoot 'VERSION') -Raw).Trim()
if ($version -notmatch '^\d+\.\d+\.\d+(-[A-Za-z0-9.-]+)?$') { throw 'Invalid VERSION.' }
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $repoRoot 'dist' }
$OutputDirectory = [IO.Path]::GetFullPath($OutputDirectory)
$distRoot = Join-Path $repoRoot 'dist'
$insideRepo = $OutputDirectory.TrimEnd('\','/').Equals($repoRoot,[StringComparison]::OrdinalIgnoreCase) -or $OutputDirectory.StartsWith($repoRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase)
if ($insideRepo -and -not ($OutputDirectory.Equals($distRoot,[StringComparison]::OrdinalIgnoreCase) -or $OutputDirectory.StartsWith($distRoot+[IO.Path]::DirectorySeparatorChar,[StringComparison]::OrdinalIgnoreCase))) { throw 'Package output inside the repo must be under dist.' }
$out = Join-Path $OutputDirectory "AftermathVI-$version"
if (Test-Path -LiteralPath $out) { throw "Refusing to overwrite: $out" }
& (Join-Path $PSScriptRoot 'Build.ps1')
$commit = 'UNCOMMITTED'
$dirty = $true
if ((Get-Command git -ErrorAction SilentlyContinue) -and (Test-Path -LiteralPath (Join-Path $repoRoot '.git'))) {
    try {
        $candidate = & git -C $repoRoot rev-parse --verify --quiet HEAD
        if ($LASTEXITCODE -eq 0) { $commit = "$candidate" }
    } catch { $commit = 'UNCOMMITTED' }
    $state = & git -C $repoRoot status --porcelain
    if ($LASTEXITCODE -ne 0) { throw 'Unable to read source state.' }
    $dirty = ($commit -eq 'UNCOMMITTED') -or [bool]$state
}
if ($dirty) { Write-Warning 'Commit the final source before publishing this candidate.' }
New-Item -ItemType Directory -Path $out -ErrorAction Stop | Out-Null
$stage = Join-Path $out 'staging'
$source = Join-Path $stage 'source'
$player = Join-Path $stage 'player'
New-Item -ItemType Directory -Path $source,$player -ErrorAction Stop | Out-Null
$sourceDirs = @('src','include','tests','config','presets','scripts','docs','LICENSES','assets','.github')
$sourceFiles = @('CMakeLists.txt','VERSION','README.md','LICENSE','CREDITS.md','.gitignore','.gitattributes')
if (Test-Path -LiteralPath (Join-Path $repoRoot '.git')) {
    $trackedSource = @(& git -C $repoRoot ls-files)
    if ($LASTEXITCODE -ne 0 -or $trackedSource.Count -eq 0) { throw 'Unable to read tracked source files.' }
    foreach ($name in $trackedSource) {
        $top = ($name -split '/')[0]
        if ($name -notin $sourceFiles -and $top -notin $sourceDirs) { throw "Unexpected tracked file: $name" }
        $destination = Join-Path $source $name
        New-Item -ItemType Directory -Path (Split-Path -Parent $destination) -Force | Out-Null
        Copy-Item -LiteralPath (Join-Path $repoRoot $name) -Destination $destination -ErrorAction Stop
    }
} else {
    foreach ($name in $sourceDirs+$sourceFiles) { Copy-Item -LiteralPath (Join-Path $repoRoot $name) -Destination $source -Recurse -ErrorAction Stop }
}
$sourceHashes = [ordered]@{}
foreach ($file in (Get-ChildItem -LiteralPath $source -Recurse -File -Force | Sort-Object FullName)) {
    $relative = $file.FullName.Substring($source.Length+1).Replace('\','/')
    if ($relative -notin $sourceFiles -and $file.Extension -notin @('.cpp','.hpp','.h','.in','.md','.ini','.ps1','.yml','.png','.txt')) { throw "Unexpected source file: $relative" }
    $sourceHashes[$relative] = (Get-FileHash -LiteralPath $file.FullName -Algorithm SHA256).Hash.ToLowerInvariant()
}
Copy-Item -LiteralPath (Join-Path $repoRoot 'build\Release\AftermathVI.asi') -Destination $player
Copy-Item -LiteralPath (Join-Path $repoRoot 'config\AftermathVI.ini') -Destination $player
foreach ($name in @('presets','LICENSES','LICENSE','CREDITS.md')) { Copy-Item -LiteralPath (Join-Path $repoRoot $name) -Destination $player -Recurse }
@"
AFTERMATH VI $version - GTA 6 PC Port Gore & Combat Overhaul
Created and maintained by Ayushx309 - https://github.com/Ayushx309/

INSTALL: Close the game. Copy AftermathVI.asi and AftermathVI.ini into your
launcher's active mods folder beside ViceHook.dll. Enable ViceHook and
AftermathVI, then start story mode. Turn off other gore mods first.

Requires Windows x64, game build 1.0.2.1 and ViceHook (installed separately).
VODKA is the development setup. Other launchers have not been tested here.
This download contains no game, launcher or third-party plugin files.

PRESETS: Brutal is the default. To change it, close the game and copy
AftermathVI.ini from Realistic, Brutal or Extreme in presets into mods.
Back up your old settings before replacing them.

OPTIONAL FISTS: Install Brutal Fistfights VI by Ridz separately, then copy
the matching BrutalFistfightsVI.ini from a preset folder beside its plugin.

F11 stops Aftermath VI until restart. Restart after editing settings.
Build and automated checks pass; the full manual gameplay checklist is pending.

UNOFFICIAL MOD
Aftermath VI is an independent single-player mod, not affiliated with, endorsed by, or approved by Rockstar Games or Take-Two Interactive.

This project provides mod files only. It does not supply GTA VI game files or assets, a PC port, a compatibility layer, or a launcher. Required software must be obtained separately and lawfully. Game names and trademarks belong to their respective owners and are referenced only to identify compatibility.

GPL-3.0-only. Credits and license are included. Complete matching source is
in AftermathVI-$version-source.zip attached to the same GitHub release.
"@ | Set-Content -LiteralPath (Join-Path $player 'README.txt') -Encoding UTF8
$manifest = [ordered]@{
    project = 'Aftermath VI'; version = $version; releaseChannel = 'stable'
    sourceCommit = $commit; sourceDirty = $dirty
    upstreamCommit = '2f1eb73c9ef3f297c81b40353c0fb52245494aa2'
    platform = 'Windows x64'; gameBuild = '1.0.2.1'
    automatedTests = 'passed'; publicBuildGameplayValidation = 'pending'
    asiSha256 = (Get-FileHash -LiteralPath (Join-Path $player 'AftermathVI.asi') -Algorithm SHA256).Hash.ToLowerInvariant()
    sourceFilesSha256 = $sourceHashes
}
$manifestPath = Join-Path $out 'release-manifest.json'
$manifest | ConvertTo-Json | Set-Content -LiteralPath $manifestPath -Encoding UTF8
Add-Type -AssemblyName System.IO.Compression.FileSystem
$playerZip = Join-Path $out "AftermathVI-$version-win64.zip"
$sourceZip = Join-Path $out "AftermathVI-$version-source.zip"
[IO.Compression.ZipFile]::CreateFromDirectory($player,$playerZip,[IO.Compression.CompressionLevel]::Optimal,$false)
[IO.Compression.ZipFile]::CreateFromDirectory($source,$sourceZip,[IO.Compression.CompressionLevel]::Optimal,$false)
foreach ($zipPath in @($playerZip,$sourceZip)) {
    $archive = [IO.Compression.ZipFile]::OpenRead($zipPath)
    try {
        $runtimes = @($archive.Entries | Where-Object { $_.Name -match '\.(asi|dll|exe|rpf|pdb|bin|dat|xvc|xex|xci|pak)$' })
        if ($zipPath -eq $playerZip) {
            if ($runtimes.Count -ne 1 -or $runtimes[0].FullName -ne 'AftermathVI.asi') { throw 'Unexpected runtime in player ZIP.' }
        } elseif ($runtimes.Count -ne 0) { throw 'Unexpected runtime in source ZIP.' }
    } finally { $archive.Dispose() }
}
$lines = foreach ($file in @($playerZip,$sourceZip,$manifestPath)) { '{0}  {1}' -f (Get-FileHash -LiteralPath $file -Algorithm SHA256).Hash.ToLowerInvariant(),(Split-Path -Leaf $file) }
$lines | Set-Content -LiteralPath (Join-Path $out 'SHA256SUMS.txt') -Encoding ASCII
Write-Output "Release files: $out"
