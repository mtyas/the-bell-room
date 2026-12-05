$ErrorActionPreference = "Stop"
$scriptDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$distDir = Join-Path (Split-Path -Parent $scriptDir) "dist"

$clapSrc = Join-Path $distDir "The Bell Room.clap"
$vst3Src = Join-Path $distDir "The Bell Room.vst3"

$clapDestDir = Join-Path $env:CommonProgramFiles "CLAP"
$vst3DestDir = Join-Path $env:CommonProgramFiles "VST3"

if (-not (Test-Path $clapDestDir)) { New-Item -ItemType Directory -Path $clapDestDir -Force | Out-Null }
if (-not (Test-Path $vst3DestDir)) { New-Item -ItemType Directory -Path $vst3DestDir -Force | Out-Null }

if (Test-Path $clapSrc) {
    Copy-Item $clapSrc (Join-Path $clapDestDir "The Bell Room.clap") -Force
    Write-Host "Installed CLAP -> $clapDestDir\The Bell Room.clap"
}
if (Test-Path $vst3Src) {
    $vst3Target = Join-Path $vst3DestDir "The Bell Room.vst3"
    if (Test-Path $vst3Target) { Remove-Item $vst3Target -Recurse -Force }
    Copy-Item $vst3Src $vst3Target -Recurse -Force
    Write-Host "Installed VST3 -> $vst3Target"
}
Write-Host "Done! Rescan plugins in your DAW."
