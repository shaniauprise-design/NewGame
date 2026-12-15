[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $EngineRoot).Path
$project = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../StealTheNoise.uproject')).Path
$build = Join-Path $root 'Engine/Build/BatchFiles/Build.bat'
$version = Get-Content -LiteralPath (Join-Path $root 'Engine/Build/Build.version') -Raw | ConvertFrom-Json
if ($version.MajorVersion -ne 5 -or $version.MinorVersion -ne 7) {
    throw "This branch targets Unreal Engine 5.7. Detected $($version.MajorVersion).$($version.MinorVersion)."
}
if (-not (Test-Path -LiteralPath $build -PathType Leaf)) { throw "Unreal Build.bat not found: $build" }
& $build StealTheNoiseEditor Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
if ($LASTEXITCODE -ne 0) { throw "Unreal build failed with exit code $LASTEXITCODE." }
Write-Host 'Editor build succeeded. Open StealTheNoise.uproject and run the two-client PIE checklist.'
