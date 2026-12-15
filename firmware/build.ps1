# Compila il firmware dell'adattatore con il bundle di strumenti dell'estensione
# pico-vscode.
#
#   .\build.ps1            compila
#   .\build.ps1 -Clean     cancella build/ e riconfigura da zero
#
# Non serve installare nulla: SDK 2.3.0, GCC 14.2, ninja, cmake, pioasm e
# picotool sono in ~/.pico-sdk. Pico-PIO-USB è in lib/.

param([switch]$Clean)

$ErrorActionPreference = "Stop"

$Pico    = Join-Path $HOME ".pico-sdk"
$Sdk     = Join-Path $Pico "sdk\2.3.0"
$Tools   = Join-Path $Pico "toolchain\14_2_Rel1"
$Ninja   = Join-Path $Pico "ninja\v1.12.1\ninja.exe"
$CMake   = Join-Path $Pico "cmake\v3.31.5\bin\cmake.exe"
$Pioasm  = Join-Path $Pico "tools\2.3.0\pioasm"
$Picotool= Join-Path $Pico "picotool\2.3.0\picotool"

foreach ($p in @($Sdk, $Tools, $Ninja, $CMake, $Pioasm, $Picotool)) {
    if (-not (Test-Path $p)) { throw "Non trovato: $p" }
}

$Root  = $PSScriptRoot
$Build = Join-Path $Root "build"

if ($Clean -and (Test-Path $Build)) {
    Remove-Item -Recurse -Force $Build
}

$env:PICO_SDK_PATH       = $Sdk
$env:PICO_TOOLCHAIN_PATH = $Tools
$env:PATH                = "$Tools\bin;" + (Split-Path $Ninja) + ";" + $env:PATH

if (-not (Test-Path (Join-Path $Build "build.ninja"))) {
    # pioasm e picotool sono strumenti di HOST. Senza questi due percorsi, CMake
    # tenta di compilarli con il cross-compiler ARM e fallisce.
    & $CMake -S $Root -B $Build -G Ninja `
        -DPICO_PLATFORM=rp2350 `
        -DPICO_TOOLCHAIN_PATH="$Tools" `
        -DCMAKE_MAKE_PROGRAM="$Ninja" `
        -Dpioasm_DIR="$Pioasm" `
        -Dpicotool_DIR="$Picotool"
    if ($LASTEXITCODE -ne 0) { throw "Configurazione di CMake fallita" }
}

& $Ninja -C $Build
if ($LASTEXITCODE -ne 0) { throw "Compilazione fallita" }

& "$Tools\bin\arm-none-eabi-size.exe" (Join-Path $Build "msx_usb_mouse.elf")
Write-Host ""
Write-Host "Fatto: $Build\msx_usb_mouse.uf2"
