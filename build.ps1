$ErrorActionPreference = "Stop"

$gpp = Get-Command g++ -ErrorAction SilentlyContinue | Select-Object -ExpandProperty Source
if (-not $gpp) {
    $localGpp = Join-Path $env:LOCALAPPDATA "w64devkit\bin\g++.exe"
    if (Test-Path $localGpp) {
        $gpp = $localGpp
    } else {
        Write-Error "g++ not found in PATH or $localGpp"
    }
}

$root = Split-Path -Parent $MyInvocation.MyCommand.Path
$outDir = Join-Path $root "build"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$exe = Join-Path $outDir "KeyFlip.exe"
$sources = @(
    (Join-Path $root "src\main.cpp"),
    (Join-Path $root "src\config.cpp"),
    (Join-Path $root "src\hotkey_dialog.cpp"),
    (Join-Path $root "src\layout.cpp"),
    (Join-Path $root "src\clipboard.cpp"),
    (Join-Path $root "src\tray.cpp")
)

Write-Host "Building KeyFlip.exe using $gpp ..."
& $gpp -std=c++20 -O2 -s -Wall -Wextra `
    -DUNICODE -D_UNICODE `
    -municode -mwindows `
    -static -static-libgcc -static-libstdc++ `
    @sources `
    -o $exe `
    -luser32 -lshell32 -ladvapi32 -lgdi32 -lole32

$sizeKb = [math]::Round((Get-Item $exe).Length / 1KB, 1)
Write-Host "Done! Built $exe ($sizeKb KB)"
