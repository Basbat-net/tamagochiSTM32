# unificado: dependencies

Not stored in git (`Drivers/` and `Middlewares/` are ignored). From this folder, run:

```
cmake -P setup.cmake
```

It downloads them and imports the project into the CubeIDE workspace `~/cubeide_workspace_tamagotchi`. In CubeIDE: File > Switch Workspace > Other… and pick that folder, then Build. The project stays in this repo folder (linked, not copied), so edits made in CubeIDE change the repo files directly.
Options: `-DWORKSPACE=<dir>`, `-DBUILD=ON` (also build), `-DCUBEIDE=<path>`.

## Tools you install yourself

| Tool | Version tested | Why |
|---|---|---|
| STM32CubeIDE | 2.3.0 (any recent 1.x/2.x should work) | Opens/builds/flashes the project. It also ships the compiler below. |
| GNU Arm toolchain `arm-none-eabi-gcc` | 14.3.rel1 (bundled with CubeIDE) | Compiler |
| CMake | 3.20 or newer | Runs `setup.cmake` |
| Git | any | `setup.cmake` downloads the libraries with it |
| Internet | first run only | Downloads are cached in `<repo>/.deps/downloads` and shared by the three projects |

Board: STM32F411E-DISCO (MCU STM32F411VETx, Cortex-M4F, 96 MHz). Firmware package the `.ioc` was made with: STM32Cube FW_F4 V1.28.3.

## Libraries `setup.cmake` installs

| Folder created | Library | Version | Source |
|---|---|---|---|
| `Drivers/CMSIS/Include` | CMSIS Core | v5.9.0 | github.com/STMicroelectronics/cmsis_core |
| `Drivers/CMSIS/Device/ST/STM32F4xx` | CMSIS Device F4 (stm32f411xe.h) | v2.6.11 | github.com/STMicroelectronics/cmsis_device_f4 |
| `Drivers/STM32F4xx_HAL_Driver` | STM32F4 HAL | v1.8.5 | github.com/STMicroelectronics/stm32f4xx_hal_driver |
| `Middlewares/Third_Party/FreeRTOS` | FreeRTOS kernel (ARM_CM4F port, heap_4) | V10.3.1 | github.com/FreeRTOS/FreeRTOS-Kernel (tag V10.3.1-kernel-only) |

HAL modules (read from `Core/Inc/stm32f4xx_hal_conf.h`): I2C, SPI, TIM, UART, GPIO, EXTI, DMA, RCC, FLASH, PWR, CORTEX.

## What the code actually uses
- **FreeRTOS** (tasks, queues): `app.cpp`, `pantalla.cpp`, `buttons.cpp`, `imu.cpp`. Our config is `Core/Inc/FreeRTOSConfig.h` (committed, do not edit it in `Middlewares/`).
- **SPI + DMA**: TFT screen (`pantalla.cpp`). **I2C**: IMU (`imu.cpp`). **GPIO/EXTI**: buttons. **TIM**: HAL timebase while FreeRTOS owns SysTick (`stm32f4xx_hal_timebase_tim.c`).
- UART is enabled in `hal_conf` but no code calls it (console output goes through SWV/ITM).
- No USB. No CubeMX-generated `main.c`: `main()` lives in `Core/Src/app.cpp`.
- Build flags (set in the `.cproject`, nothing to do): C++ with `-fno-exceptions -fno-rtti`, `-u _printf_float -u _scanf_float`, `STM32_THREAD_SAFE_STRATEGY=2`.

The older `tools/fetch_freertos.sh|.ps1` do the FreeRTOS part only; `setup.cmake` replaces them.
