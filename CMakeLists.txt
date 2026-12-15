cmake_minimum_required(VERSION 3.25)
project(tamagotchi LANGUAGES C CXX ASM)

set(CMAKE_C_FLAGS_DEBUG   "-O0 -g3")
set(CMAKE_CXX_FLAGS_DEBUG "-O0 -g3")
set(CMAKE_C_FLAGS_RELEASE   "-Os -g0")
set(CMAKE_CXX_FLAGS_RELEASE "-Os -g0")

include(cmake/Stm32F411.cmake)

option(BUILD_UNIFICADO "Build firmware/unificado (FreeRTOS + IMU + buttons + screen)" ON)
option(BUILD_TFT_NICO  "Build firmware/tft_nico (Nico's TFT port)"                    ON)
option(BUILD_OLED      "Build firmware/oled (first OLED prototype)"                   ON)

if(BUILD_UNIFICADO)
    add_stm32f411_firmware(unificado ROOT "${CMAKE_SOURCE_DIR}/firmware/unificado"
        FREERTOS PRINTF_FLOAT DEFINES STM32_THREAD_SAFE_STRATEGY=2)
endif()
if(BUILD_TFT_NICO)
    add_stm32f411_firmware(tft_nico ROOT "${CMAKE_SOURCE_DIR}/firmware/tft_nico" USB_HOST)
endif()
if(BUILD_OLED)
    add_stm32f411_firmware(oled ROOT "${CMAKE_SOURCE_DIR}/firmware/oled/TAMAGOCHI" USB_HOST)
endif()
