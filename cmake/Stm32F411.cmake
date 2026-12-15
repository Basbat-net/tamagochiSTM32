# add_stm32f411_firmware(<target> ROOT <project folder> [USB_HOST] [FREERTOS] [PRINTF_FLOAT] [DEFINES ...])
#
# Builds a CubeIDE-style project (Core/, USB_HOST/, STM32F411VETX_FLASH.ld) against the downloaded ST/FreeRTOS code.
# Produces <target>.elf / .hex / .bin in <build>/bin.
include(${CMAKE_CURRENT_LIST_DIR}/Dependencies.cmake)

function(add_stm32f411_firmware target)
    cmake_parse_arguments(A "USB_HOST;FREERTOS;PRINTF_FLOAT" "ROOT" "DEFINES" ${ARGN})
    if(NOT A_ROOT)
        message(FATAL_ERROR "add_stm32f411_firmware(${target}): ROOT is required")
    endif()

    tam_fetch_stm32_core()

    # --- sources: the project's own code ---
    file(GLOB_RECURSE own_src CONFIGURE_DEPENDS
        "${A_ROOT}/Core/Src/*.c" "${A_ROOT}/Core/Src/*.cpp" "${A_ROOT}/Core/Startup/*.s")
    set(inc "${A_ROOT}/Core/Inc")
    if(EXISTS "${A_ROOT}/Core/ThreadSafe")
        list(APPEND inc "${A_ROOT}/Core/ThreadSafe")
    endif()

    # --- sources: ST HAL (every module; the ones not enabled in stm32f4xx_hal_conf.h compile to nothing, like in CubeIDE) ---
    file(GLOB hal_src CONFIGURE_DEPENDS "${ST_HAL_DIR}/Src/*.c")
    list(FILTER hal_src EXCLUDE REGEX "_template\\.c$")
    list(APPEND inc "${ST_HAL_DIR}/Inc" "${ST_HAL_DIR}/Inc/Legacy" "${ST_CMSIS_DEV_DIR}/Include" "${ST_CMSIS_DIR}/Include")

    set(extra_src "")
    if(A_USB_HOST)
        tam_fetch_usb_host()
        file(GLOB usb_src CONFIGURE_DEPENDS "${ST_USB_HOST_DIR}/Src/*.c" "${ST_USB_HOST_DIR}/Core/Src/*.c" "${ST_USB_HOST_DIR}/Class/CDC/Src/*.c")
        list(FILTER usb_src EXCLUDE REGEX "_template\\.c$")
        file(GLOB_RECURSE usb_app CONFIGURE_DEPENDS "${A_ROOT}/USB_HOST/*.c")
        list(APPEND extra_src ${usb_src} ${usb_app})
        list(APPEND inc "${ST_USB_HOST_DIR}/Core/Inc" "${ST_USB_HOST_DIR}/Class/CDC/Inc"
                        "${A_ROOT}/USB_HOST/App" "${A_ROOT}/USB_HOST/Target")
    endif()
    if(A_FREERTOS)
        tam_fetch_freertos()
        set(rtos_port "${FREERTOS_DIR}/portable/GCC/ARM_CM4F")
        list(APPEND extra_src
            ${FREERTOS_DIR}/event_groups.c ${FREERTOS_DIR}/list.c ${FREERTOS_DIR}/queue.c
            ${FREERTOS_DIR}/stream_buffer.c ${FREERTOS_DIR}/tasks.c ${FREERTOS_DIR}/timers.c
            ${rtos_port}/port.c ${FREERTOS_DIR}/portable/MemMang/heap_4.c)
        list(APPEND inc "${FREERTOS_DIR}/include" "${rtos_port}")
    endif()

    add_executable(${target} ${own_src} ${hal_src} ${extra_src})
    set_target_properties(${target} PROPERTIES
        SUFFIX ".elf"
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        C_STANDARD 11 C_EXTENSIONS ON
        CXX_STANDARD 17 CXX_EXTENSIONS ON)
    target_include_directories(${target} PRIVATE ${inc})
    target_compile_definitions(${target} PRIVATE
        USE_HAL_DRIVER STM32F411xE ${A_DEFINES} $<$<CONFIG:Debug>:DEBUG>)

    set(cpu -mcpu=cortex-m4 -mthumb -mfpu=fpv4-sp-d16 -mfloat-abi=hard)
    target_compile_options(${target} PRIVATE ${cpu}
        -ffunction-sections -fdata-sections -fstack-usage
        $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>
        $<$<COMPILE_LANGUAGE:CXX>:-fno-use-cxa-atexit>)
    target_compile_options(${target} PRIVATE
        $<$<COMPILE_LANGUAGE:ASM>:-x> $<$<COMPILE_LANGUAGE:ASM>:assembler-with-cpp>)

    set(ld_script "${A_ROOT}/STM32F411VETX_FLASH.ld")
    target_link_options(${target} PRIVATE ${cpu}
        -T${ld_script} -specs=nano.specs -specs=nosys.specs
        -Wl,-Map=${CMAKE_BINARY_DIR}/bin/${target}.map -Wl,--gc-sections -Wl,--print-memory-usage -static)
    if(A_PRINTF_FLOAT)
        target_link_options(${target} PRIVATE -Wl,-u,_printf_float -Wl,-u,_scanf_float)
    endif()
    set_target_properties(${target} PROPERTIES LINK_DEPENDS "${ld_script}")

    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND ${CMAKE_OBJCOPY} -O ihex   $<TARGET_FILE:${target}> ${CMAKE_BINARY_DIR}/bin/${target}.hex
        COMMAND ${CMAKE_OBJCOPY} -O binary $<TARGET_FILE:${target}> ${CMAKE_BINARY_DIR}/bin/${target}.bin
        COMMAND ${CMAKE_SIZE} $<TARGET_FILE:${target}>
        VERBATIM)
endfunction()
