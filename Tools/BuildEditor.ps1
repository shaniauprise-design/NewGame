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
$editor = Join-Path $root 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
$materials = (Resolve-Path (Join-Path $PSScriptRoot 'Hotel/build_materials.py')).Path
& $editor $project -run=pythonscript "-script=$materials" -unattended -nop4 -nosplash
if ($LASTEXITCODE -ne 0) { throw "Hotel material generation failed with exit code $LASTEXITCODE." }
foreach ($name in 'Walnut','DarkOak','Limestone','Pietra','Bronze','LiftSteel','Carpet','WoolBorder','Enamel','Linen','Plaster') {
    if (!(Test-Path (Join-Path (Split-Path $project) "Content/Hotel/Finishes/M_NS_$name.uasset"))) {
        throw "Missing generated hotel finish $name"
    }
}
Write-Host 'Editor and hotel finishes ready. Open the project and run the two-client route.'
