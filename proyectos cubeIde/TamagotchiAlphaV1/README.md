## 1. Drivers (ST HAL + CMSIS), generados por CubeIDE
1. Instalad el paquete de firmware **STM32Cube FW_F4 V1.28.3**
   (STM32CubeIDE: *Help → Manage Embedded Software Packages → STM32F4*).
2. File → Import → *Existing Projects into Workspace* → seleccionad esta carpeta.
3. Abrid `TamagotchiAlphaV1.ioc` y pulsad **Generate Code** (Alt+K).
   Esto recrea `Drivers/`. Vuestro código propio en `Core/` se conserva, porque está dentro de bloques `USER CODE`.

## 2. FreeRTOS (V10.3.1), descargado con script
No forma parte del `.ioc`, así que CubeIDE no lo crea. Necesita tener `git` instalado.

- Linux / macOS / Git Bash: `tools/fetch_freertos.sh`
- Windows PowerShell: `.\tools\fetch_freertos.ps1`

## 3. Compilar
(O saltaos los pasos 1-2 y usad la compilación con CMake desde la raíz del repositorio: `cmake --workflow --preset release`.)

Project → Build. Si se queja de que falta `stm32f4xx_hal.h` o `FreeRTOS.h`, os saltasteis el paso 1 o el 2.

## Normas del equipo
- No hagáis commit de `Debug/`, `Release/`, `.metadata/`, ni de `Drivers/` y `Middlewares/` de aquí (el `.gitignore` de la raíz los bloquea).
- `Core/Inc/FreeRTOSConfig.h` es nuestro y **sí** se sube a git. Editadlo ahí, no en `Middlewares/`.
