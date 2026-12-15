[CmdletBinding()]
param([Parameter(Mandatory=$true)][string]$EngineRoot)
$ErrorActionPreference = 'Stop'
$engine = (Resolve-Path -LiteralPath $EngineRoot).Path
if (Test-Path -LiteralPath (Join-Path $engine 'Engine/Build/InstalledBuild.txt')) {
    throw 'Dedicated matches use an Unreal 5.9 source build. For a Launcher playtest run Playtest.cmd.'
}
$project = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../StealTheNoise.uproject')).Path
$build = Join-Path $engine 'Engine/Build/BatchFiles/Build.bat'
$editor = Join-Path $engine 'Engine/Binaries/Win64/UnrealEditor-Cmd.exe'
& (Join-Path $PSScriptRoot 'BuildEditor.ps1') -EngineRoot $engine
foreach ($role in 'Server', 'Client') {
    $target = "StealTheNoise$role"
    & $build $target Win64 Development "-Project=$project" -WaitMutex -NoHotReloadFromIDE
    if ($LASTEXITCODE -ne 0) { throw "Build failed for $target" }
    & $editor $project -run=Cook "-TargetPlatform=Windows$role" "-Map=/Engine/Maps/Entry" -unattended -nop4 -nosplash
    if ($LASTEXITCODE -ne 0) { throw "Cook failed for Windows$role" }
    $binary = Join-Path (Split-Path $project) "Binaries/Win64/$target.exe"
    if (!(Test-Path -LiteralPath $binary -PathType Leaf)) { throw "Missing binary $binary" }
}
