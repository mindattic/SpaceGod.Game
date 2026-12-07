[CmdletBinding()]
param(
  [string]$EngineVersion = '5.8'
)

<#
.SYNOPSIS
Turn on CPU access for the USC, SSC and Star Sparrow kit meshes already imported (US-T1003), so a packaged build keeps
the vertex copy nav lights, the hull profile and thruster jets read. The import scripts set it on every new import; this
fixes meshes imported before them, in place, without the source packs or Blender. Runs tools/reflag_kit_cpu_access.py
headless (UnrealEditor-Cmd -run=pythonscript). Close any editor that has the project open first.
#>

$ErrorActionPreference = 'Stop'
. "$PSScriptRoot/engine.ps1"
$repo = Split-Path -Parent $PSScriptRoot
$project = Join-Path $repo 'Cpp\SpaceGod.uproject'
$engine = Find-UnrealEngine $EngineVersion
$editor = Join-Path $engine 'Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$script = (Join-Path $PSScriptRoot 'reflag_kit_cpu_access.py') -replace '\\', '/'
& $editor $project -run=pythonscript "-script=$script" -unattended -nop4 -nosplash -stdout -FullStdOutLogOutput |
  Where-Object { $_ -match 'KitCpuAccess|Error' }
if ($LASTEXITCODE) { throw "Kit CPU access pass failed (exit $LASTEXITCODE)." }
