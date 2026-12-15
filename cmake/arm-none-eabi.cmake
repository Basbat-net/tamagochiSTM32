# Toolchain file: cross-compiling for the STM32F411 (Cortex-M4F) with the GNU Arm Embedded toolchain.
# Works on Linux and Windows. The compiler is looked for, in this order:
#   1. the ARM_TOOLCHAIN_BIN environment variable (folder that contains arm-none-eabi-gcc)
#   2. the PATH
#   3. the toolchain bundled with STM32CubeIDE (default install folders)
set(CMAKE_SYSTEM_NAME Generic)
set(CMAKE_SYSTEM_PROCESSOR arm)

set(_cubeide_globs
    "$ENV{ProgramFiles}/STMicroelectronics/STM32Cube/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin"
    "C:/ST/STM32CubeIDE_*/STM32CubeIDE/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin"
    "/opt/st/stm32cubeide_*/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin"
    "$ENV{HOME}/st/stm32cubeide_*/plugins/com.st.stm32cube.ide.mcu.externaltools.gnu-tools-for-stm32.*/tools/bin")
file(GLOB _cubeide_bins ${_cubeide_globs})

find_program(_ARM_GCC arm-none-eabi-gcc HINTS ENV ARM_TOOLCHAIN_BIN PATHS ${_cubeide_bins})
if(NOT _ARM_GCC)
    message(FATAL_ERROR
        "arm-none-eabi-gcc not found.\n"
        "Install the GNU Arm Embedded toolchain (or STM32CubeIDE) and either add it to the PATH "
        "or set ARM_TOOLCHAIN_BIN to its bin folder.")
endif()
get_filename_component(_ARM_BIN "${_ARM_GCC}" DIRECTORY)

set(CMAKE_C_COMPILER   "${_ARM_BIN}/arm-none-eabi-gcc${CMAKE_EXECUTABLE_SUFFIX}")
set(CMAKE_CXX_COMPILER "${_ARM_BIN}/arm-none-eabi-g++${CMAKE_EXECUTABLE_SUFFIX}")
set(CMAKE_ASM_COMPILER "${_ARM_BIN}/arm-none-eabi-gcc${CMAKE_EXECUTABLE_SUFFIX}")
set(CMAKE_OBJCOPY      "${_ARM_BIN}/arm-none-eabi-objcopy${CMAKE_EXECUTABLE_SUFFIX}" CACHE INTERNAL "")
set(CMAKE_SIZE         "${_ARM_BIN}/arm-none-eabi-size${CMAKE_EXECUTABLE_SUFFIX}" CACHE INTERNAL "")

# No OS to run test programs on: only compile, never link, while probing the compiler
set(CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY)
set(CMAKE_FIND_ROOT_PATH_MODE_PROGRAM NEVER)
set(CMAKE_FIND_ROOT_PATH_MODE_LIBRARY ONLY)
set(CMAKE_FIND_ROOT_PATH_MODE_INCLUDE ONLY)
