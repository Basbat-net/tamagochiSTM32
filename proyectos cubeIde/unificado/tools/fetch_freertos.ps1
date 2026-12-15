# Downloads the FreeRTOS kernel files this project needs into Middlewares\Third_Party\FreeRTOS.
# Usage (PowerShell, from smt32Tam\):  .\tools\fetch_freertos.ps1
$ErrorActionPreference = "Stop"
$Version = "V10.3.1-kernel-only"   # git tag; kernel V10.3.1
$Project = Split-Path -Parent $PSScriptRoot
$Dest    = Join-Path $Project "Middlewares\Third_Party\FreeRTOS"
$Tmp     = Join-Path ([IO.Path]::GetTempPath()) ("frk_" + [guid]::NewGuid())

git clone --quiet --depth 1 --branch $Version https://github.com/FreeRTOS/FreeRTOS-Kernel.git $Tmp
if ($LASTEXITCODE -ne 0) { throw "git clone failed" }

if (Test-Path $Dest) { Remove-Item -Recurse -Force $Dest }
$src = "$Dest\Source"
New-Item -ItemType Directory -Force "$src\include","$src\portable\GCC\ARM_CM4F","$src\portable\MemMang" | Out-Null
Copy-Item "$Tmp\LICENSE" "$Dest\LICENSE"
foreach ($f in "event_groups","list","queue","stream_buffer","tasks","timers") { Copy-Item "$Tmp\$f.c" $src }
Copy-Item "$Tmp\include\*.h" "$src\include"
Copy-Item "$Tmp\portable\GCC\ARM_CM4F\port.c","$Tmp\portable\GCC\ARM_CM4F\portmacro.h" "$src\portable\GCC\ARM_CM4F"
Copy-Item "$Tmp\portable\MemMang\heap_4.c" "$src\portable\MemMang"
Remove-Item -Recurse -Force $Tmp
Write-Host "Done: $Dest"
