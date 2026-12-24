[CmdletBinding()]
param(
    [ValidateSet('Realistic','Brutal','Extreme')][string]$Preset = 'Brutal',
    [Parameter(Mandatory=$true)][string]$ModsPath,
    [switch]$IncludeFistfights
)
$ErrorActionPreference = 'Stop'
if (Get-Process -Name vodka,game_scarlett_master -ErrorAction SilentlyContinue) {
    throw 'Close the game before changing presets.'
}
$resolvedMods = (Resolve-Path -LiteralPath $ModsPath).Path
if (-not (Test-Path -LiteralPath (Join-Path $resolvedMods 'AftermathVI.asi') -PathType Leaf)) {
    throw 'Choose the mods folder containing AftermathVI.asi.'
}
$presetFolder = Join-Path (Split-Path -Parent $PSScriptRoot) "presets\$Preset"
$names = @('AftermathVI.ini')
if ($IncludeFistfights) {
    if (-not (Test-Path -LiteralPath (Join-Path $resolvedMods 'BrutalFistfightsVI.asi') -PathType Leaf)) {
        throw 'Optional fistfight plugin is not installed here.'
    }
    $names += 'BrutalFistfightsVI.ini'
}
foreach ($name in $names) {
    if (-not (Test-Path -LiteralPath (Join-Path $presetFolder $name) -PathType Leaf)) { throw "Missing preset: $name" }
}
$backup = Join-Path $resolvedMods ('AftermathVI-preset-backup-' + (Get-Date -Format 'yyyyMMdd-HHmmss') + '-' + [guid]::NewGuid().ToString('N').Substring(0,8))
New-Item -ItemType Directory -Path $backup -ErrorAction Stop | Out-Null
$previous = @{}
foreach ($name in $names) {
    $previous[$name] = Test-Path -LiteralPath (Join-Path $resolvedMods $name) -PathType Leaf
    if ($previous[$name]) {
        Copy-Item -LiteralPath (Join-Path $resolvedMods $name) -Destination (Join-Path $backup $name) -ErrorAction Stop
    }
}
try {
    foreach ($name in $names) {
        Copy-Item -LiteralPath (Join-Path $presetFolder $name) -Destination (Join-Path $resolvedMods $name) -Force -ErrorAction Stop
    }
} catch {
    foreach ($name in $names) {
        $target = Join-Path $resolvedMods $name
        if ($previous[$name]) { Copy-Item -LiteralPath (Join-Path $backup $name) -Destination $target -Force }
        elseif (Test-Path -LiteralPath $target -PathType Leaf) { Remove-Item -LiteralPath $target }
    }
    throw
}
Write-Output "$Preset applied. Previous configurations: $backup"
