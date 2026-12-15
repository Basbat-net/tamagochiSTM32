# Sets up tft_nico from scratch: run it from this folder and everything gets ready.
#
#   cd <this folder> && cmake -P setup.cmake
#
# 1. Downloads the third-party code into Drivers/ and Middlewares/ (git-ignored, not stored in the repo).
# 2. Imports this project, in place, into a STM32CubeIDE workspace (default ~/cubeide_workspace_tamagotchi, outside the repo).
# Then open STM32CubeIDE with that workspace and build. What gets installed is listed in DEPENDENCIES.md.
# Options (before -P): -DWORKSPACE=<dir>  -DCUBEIDE=<path>  -DBUILD=ON (also build Debug)
# Requires cmake >= 3.20, git and STM32CubeIDE.
cmake_minimum_required(VERSION 3.20)
get_filename_component(PROJECT_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
include("${PROJECT_DIR}/../cmake/CubeIdeDeps.cmake")

message(STATUS "Setting up tft_nico in ${PROJECT_DIR}")
cubeide_install_st_core("${PROJECT_DIR}")          # CMSIS + STM32F4 HAL (modules read from Core/Inc/stm32f4xx_hal_conf.h)
cubeide_install_usb_host("${PROJECT_DIR}")         # USB Host library (CDC class), used by USB_HOST/
cubeide_setup_workspace("${PROJECT_DIR}")   # imports this project into the CubeIDE workspace (see options in CubeIdeDeps.cmake)
