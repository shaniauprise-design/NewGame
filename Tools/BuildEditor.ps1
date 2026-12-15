[CmdletBinding()]
param([string]$EngineRoot = (Join-Path $env:ProgramFiles 'Epic Games\UE_5.9'))
$ErrorActionPreference = 'Stop'
$root = (Resolve-Path -LiteralPath $EngineRoot).Path
$entry = (Resolve-Path -LiteralPath (Join-Path $PSScriptRoot '../Playtest.cmd')).Path
& $entry $root '--build-only'
if ($LASTEXITCODE -ne 0) { throw "UE 5.9 editor preparation failed. See the first error above." }
