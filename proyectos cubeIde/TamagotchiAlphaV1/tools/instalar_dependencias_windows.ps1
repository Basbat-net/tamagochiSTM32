# ==============================================================================
#  Instalador nativo de dependencias para Windows (sin CMake ni Git)
#  Descarga las versiones exactas de CMSIS, STM32F4 HAL y FreeRTOS V10.3.1
#  definidas en proyectos cubeIde/cmake/CubeIdeDeps.cmake.
# ==============================================================================
$ErrorActionPreference = "Stop"
[Net.ServicePointManager]::SecurityProtocol = [Net.SecurityProtocolType]::Tls12

$ProjectDir = Split-Path -Parent $PSScriptRoot
$TempDir    = Join-Path ([IO.Path]::GetTempPath()) ("tamagotchi_deps_" + [guid]::NewGuid().ToString("N"))

Write-Host "==========================================================" -ForegroundColor Cyan
Write-Host " Instalando Drivers y FreeRTOS para TamagotchiAlphaV1"       -ForegroundColor Cyan
Write-Host " Carpeta: $ProjectDir"                                      -ForegroundColor Cyan
Write-Host "==========================================================" -ForegroundColor Cyan

function Download-And-Extract {
    param(
        [string]$Name,
        [string]$Url
    )
    $zipPath = Join-Path $TempDir "$Name.zip"
    $outPath = Join-Path $TempDir $Name
    Write-Host "-> Descargando $Name ..." -ForegroundColor Yellow
    Invoke-WebRequest -Uri $Url -OutFile $zipPath -UseBasicParsing
    Write-Host "   Descomprimiendo $Name ..."
    Expand-Archive -LiteralPath $zipPath -DestinationPath $outPath -Force
    $sub = Get-ChildItem -LiteralPath $outPath -Directory | Select-Object -First 1
    return $sub.FullName
}

try {
    New-Item -ItemType Directory -Force -Path $TempDir | Out-Null

    $cmsisCore = Download-And-Extract -Name "cmsis_core" `
        -Url "https://github.com/STMicroelectronics/cmsis_core/archive/refs/tags/v5.9.0.zip"
    $cmsisDev  = Download-And-Extract -Name "cmsis_device_f4" `
        -Url "https://github.com/STMicroelectronics/cmsis_device_f4/archive/refs/tags/v2.6.11.zip"
    $halDir    = Download-And-Extract -Name "stm32f4xx_hal_driver" `
        -Url "https://github.com/STMicroelectronics/stm32f4xx_hal_driver/archive/refs/tags/v1.8.5.zip"
    $rtosDir   = Download-And-Extract -Name "freertos_kernel" `
        -Url "https://github.com/FreeRTOS/FreeRTOS-Kernel/archive/refs/tags/V10.3.1-kernel-only.zip"

    # ---- 1. Drivers (CMSIS + HAL) ----
    $driversDir = Join-Path $ProjectDir "Drivers"
    if (Test-Path -LiteralPath $driversDir) {
        Remove-Item -LiteralPath $driversDir -Recurse -Force
    }

    $cmsisIncDst = Join-Path $driversDir "CMSIS\Include"
    New-Item -ItemType Directory -Force -Path $cmsisIncDst | Out-Null
    Copy-Item -Path (Join-Path $cmsisCore "Include\*.h") -Destination $cmsisIncDst -Force
    if (Test-Path -LiteralPath (Join-Path $cmsisCore "LICENSE.txt")) {
        Copy-Item -LiteralPath (Join-Path $cmsisCore "LICENSE.txt") -Destination (Join-Path $driversDir "CMSIS") -Force
    }

    $devIncDst = Join-Path $driversDir "CMSIS\Device\ST\STM32F4xx\Include"
    New-Item -ItemType Directory -Force -Path $devIncDst | Out-Null
    foreach ($f in @("stm32f411xe.h", "stm32f4xx.h", "system_stm32f4xx.h")) {
        Copy-Item -LiteralPath (Join-Path $cmsisDev "Include\$f") -Destination $devIncDst -Force
    }
    if (Test-Path -LiteralPath (Join-Path $cmsisDev "LICENSE.md")) {
        Copy-Item -LiteralPath (Join-Path $cmsisDev "LICENSE.md") -Destination (Join-Path $driversDir "CMSIS\Device\ST\STM32F4xx") -Force
    }

    # Leer modulos HAL activos en Core\Inc\stm32f4xx_hal_conf.h
    $halConf = Join-Path $ProjectDir "Core\Inc\stm32f4xx_hal_conf.h"
    if (-not (Test-Path -LiteralPath $halConf)) {
        throw "No se encontro $halConf"
    }
    $modules = @()
    foreach ($line in (Get-Content -LiteralPath $halConf)) {
        if ($line -match '^\s*#define\s+HAL_([A-Z0-9_]+)_MODULE_ENABLED') {
            $modules += $Matches[1].ToLower()
        }
    }

    $halFiles = [System.Collections.Generic.HashSet[string]]::new()
    [void]$halFiles.Add("stm32f4xx_hal")
    foreach ($m in $modules) {
        [void]$halFiles.Add("stm32f4xx_hal_$m")
        [void]$halFiles.Add("stm32f4xx_hal_${m}_ex")
        if ($m -eq "flash") {
            [void]$halFiles.Add("stm32f4xx_hal_flash_ramfunc")
        }
        if ($m -eq "hcd" -or $m -eq "pcd") {
            [void]$halFiles.Add("stm32f4xx_ll_usb")
        }
    }

    $halDst    = Join-Path $driversDir "STM32F4xx_HAL_Driver"
    $halSrcDst = Join-Path $halDst "Src"
    $halIncDst = Join-Path $halDst "Inc"
    New-Item -ItemType Directory -Force -Path $halSrcDst, $halIncDst | Out-Null

    foreach ($f in $halFiles) {
        $srcFile = Join-Path $halDir "Src\$f.c"
        if (Test-Path -LiteralPath $srcFile) {
            Copy-Item -LiteralPath $srcFile -Destination $halSrcDst -Force
        }
    }
    Get-ChildItem -LiteralPath (Join-Path $halDir "Inc") -Filter "*.h" |
        Where-Object { $_.Name -notlike "*_template.h" } |
        ForEach-Object { Copy-Item -LiteralPath $_.FullName -Destination $halIncDst -Force }
    Copy-Item -LiteralPath (Join-Path $halDir "Inc\Legacy") -Destination $halIncDst -Recurse -Force
    if (Test-Path -LiteralPath (Join-Path $halDir "LICENSE.md")) {
        Copy-Item -LiteralPath (Join-Path $halDir "LICENSE.md") -Destination $halDst -Force
    }
    Write-Host "OK Drivers/ instalado (modulos HAL: $($modules -join ', '))" -ForegroundColor Green

    # ---- 2. Middlewares (FreeRTOS V10.3.1) ----
    $rtosDst    = Join-Path $ProjectDir "Middlewares\Third_Party\FreeRTOS"
    $rtosSrcDst = Join-Path $rtosDst "Source"
    if (Test-Path -LiteralPath $rtosDst) {
        Remove-Item -LiteralPath $rtosDst -Recurse -Force
    }
    New-Item -ItemType Directory -Force -Path `
        (Join-Path $rtosSrcDst "include"), `
        (Join-Path $rtosSrcDst "portable\GCC\ARM_CM4F"), `
        (Join-Path $rtosSrcDst "portable\MemMang") | Out-Null

    foreach ($f in @("event_groups", "list", "queue", "stream_buffer", "tasks", "timers")) {
        Copy-Item -LiteralPath (Join-Path $rtosDir "$f.c") -Destination $rtosSrcDst -Force
    }
    Copy-Item -Path (Join-Path $rtosDir "include\*.h") -Destination (Join-Path $rtosSrcDst "include") -Force
    Copy-Item -LiteralPath (Join-Path $rtosDir "portable\GCC\ARM_CM4F\port.c") -Destination (Join-Path $rtosSrcDst "portable\GCC\ARM_CM4F") -Force
    Copy-Item -LiteralPath (Join-Path $rtosDir "portable\GCC\ARM_CM4F\portmacro.h") -Destination (Join-Path $rtosSrcDst "portable\GCC\ARM_CM4F") -Force
    Copy-Item -LiteralPath (Join-Path $rtosDir "portable\MemMang\heap_4.c") -Destination (Join-Path $rtosSrcDst "portable\MemMang") -Force
    if (Test-Path -LiteralPath (Join-Path $rtosDir "LICENSE")) {
        Copy-Item -LiteralPath (Join-Path $rtosDir "LICENSE") -Destination $rtosDst -Force
    }
    Write-Host "OK Middlewares/Third_Party/FreeRTOS/ instalado (V10.3.1)" -ForegroundColor Green

    Write-Host ""
    Write-Host "==========================================================" -ForegroundColor Green
    Write-Host " LISTO! Ya tienes Drivers/ y Middlewares/ instalados."       -ForegroundColor Green
    Write-Host " En STM32CubeIDE: clic derecho en proyecto -> Refresh (F5)" -ForegroundColor Green
    Write-Host " y despues Project -> Clean -> Build."                      -ForegroundColor Green
    Write-Host "==========================================================" -ForegroundColor Green
}
finally {
    if (Test-Path -LiteralPath $TempDir) {
        Remove-Item -LiteralPath $TempDir -Recurse -Force -ErrorAction SilentlyContinue
    }
}
