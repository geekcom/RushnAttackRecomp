# Build the release profile and package a player zip for Windows x64 (no ROM inside).
# Usage: tools\package.ps1 -Rom "C:\path\Rush'n Attack (USA).nes" -Version 1.0.0
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][string]$Version,
    [string]$OutputDirectory
)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
if (-not $OutputDirectory) { $OutputDirectory = Join-Path $root 'release' }
New-Item -ItemType Directory -Force $OutputDirectory | Out-Null
& (Join-Path $root 'nesrecomp\tools\package_cycle_windows.ps1') `
    -ProjectRoot $root -Target RushnAttackRecomp -Title "Rush'n Attack Recomp" -Rom $Rom `
    -BuildDir build_release -Toolchain MSVC -OutputDirectory $OutputDirectory `
    -ArchiveName "RushnAttackRecomp-v$Version-Windows-x64.zip" `
    -AdditionalFiles @{ 'recomplauncher.json' = (Join-Path $root 'recomplauncher.json')
                        'README.md' = (Join-Path $root 'README.md')
                        'licenses/RecompAchievements-LICENSE.txt' = (Join-Path $root 'rl-achievements\LICENSE')
                        'licenses/rcheevos-LICENSE.txt' = (Join-Path $root 'rl-achievements\sdk\third_party\rcheevos\LICENSE')
                        'licenses/cJSON-LICENSE.txt' = (Join-Path $root 'rl-achievements\sdk\third_party\cjson\LICENSE') }
