param([string]$Compiler = 'g++.exe', [switch]$Preview)
$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $PSScriptRoot
$game = Join-Path $root 'KodeckRacing'
$out = Join-Path ([System.IO.Path]::GetTempPath()) ('Kodeck-' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $out | Out-Null
Write-Output "Host test output in $out"
Push-Location $out
try {
    $cpp = @('-std=c++11','-O2','-Wall','-Wextra')
    $mock = @('-DK3D_TEST_RAW',"-I$PSScriptRoot","-I$game")
    & $Compiler @cpp @mock -c "$game/K3DMeshes.cpp" -o meshes.o
    if ($LASTEXITCODE) { throw 'Mesh compilation failed' }
    foreach ($case in @('test','story_test','story_run','duel_test','video_test','showroom_test','geometry_test','rival_test','music_test','surface_test','net_test','dma_test')) {
        $flags = $cpp
        $objects = @()
        if ($case -eq 'dma_test') {
            $flags += @('-DARDUINO_ARCH_ESP32',"-I$PSScriptRoot/dma_mock","-I$game")
        } else {
            $flags += $mock
            if ($case -eq 'test') { $flags += @('-pthread','-DK3D_TEST_THREADS') }
            if ($case -in @('test','story_test','story_run','duel_test','video_test','showroom_test','geometry_test','rival_test')) { $objects += 'meshes.o' }
        }
        & $Compiler @flags "$PSScriptRoot/$case.cpp" @objects -o "$case.exe"
        if ($LASTEXITCODE) { throw "Compilation failed for $case" }
        $opt = @()
        if ($Preview -and $case -eq 'test') { $opt += '--preview' }
        & ".\$case.exe" @opt
        if ($LASTEXITCODE) { throw "Failed test $case" }
    }
} finally {
    Pop-Location
}
