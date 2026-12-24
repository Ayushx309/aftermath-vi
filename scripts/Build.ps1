[CmdletBinding()]
param()
$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
$buildPath = Join-Path $repoRoot 'build'
& cmake -S $repoRoot -B $buildPath -G 'Visual Studio 17 2022' -A x64 -DBUILD_TESTING=ON
if ($LASTEXITCODE -ne 0) { throw 'CMake configuration failed.' }
& cmake --build $buildPath --config Release
if ($LASTEXITCODE -ne 0) { throw 'Release build failed.' }
& ctest --test-dir $buildPath -C Release --output-on-failure
if ($LASTEXITCODE -ne 0) { throw 'Regression tests failed.' }
Write-Output "Built and tested: $(Join-Path $buildPath 'Release\AftermathVI.asi')"
