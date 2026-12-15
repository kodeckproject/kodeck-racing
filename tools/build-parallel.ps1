param([Parameter(Mandatory=$true)][string]$Fqbn)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
& arduino-cli compile --fqbn $Fqbn --jobs 0 --build-path (Join-Path $Root '.build') (Join-Path $Root 'KodeckRacing')
exit $LASTEXITCODE
