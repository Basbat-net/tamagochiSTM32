# Third-party code that is NOT stored in this repository. It is downloaded at configure time
# (needs git + internet the first time) into <repo>/.deps and reused afterwards.
# Versions are pinned to the ones the projects were created with (STM32Cube FW_F4 V1.28.3 + CubeIDE).
include(FetchContent)
set(FETCHCONTENT_BASE_DIR "${CMAKE_SOURCE_DIR}/.deps")   # shared by all presets, ignored by git
set(FETCHCONTENT_QUIET OFF)

# These repos are not CMake projects (or we do not want theirs): SOURCE_SUBDIR points to a folder that does not exist,
# so FetchContent only downloads them.
macro(_tam_fetch name repo tag)
    FetchContent_Declare(${name}
        GIT_REPOSITORY ${repo}
        GIT_TAG        ${tag}
        GIT_SHALLOW    TRUE
        SOURCE_SUBDIR  _download_only)
    FetchContent_MakeAvailable(${name})
endmacro()

function(tam_fetch_stm32_core)
    _tam_fetch(st_hal_driver  https://github.com/STMicroelectronics/stm32f4xx_hal_driver.git v1.8.5)
    _tam_fetch(st_cmsis_device https://github.com/STMicroelectronics/cmsis_device_f4.git      v2.6.11)
    _tam_fetch(st_cmsis_core  https://github.com/STMicroelectronics/cmsis_core.git            v5.9.0)
    set(ST_HAL_DIR       "${st_hal_driver_SOURCE_DIR}"   PARENT_SCOPE)
    set(ST_CMSIS_DEV_DIR "${st_cmsis_device_SOURCE_DIR}" PARENT_SCOPE)
    set(ST_CMSIS_DIR     "${st_cmsis_core_SOURCE_DIR}"   PARENT_SCOPE)
endfunction()

function(tam_fetch_usb_host)
    _tam_fetch(st_usb_host https://github.com/STMicroelectronics/stm32_mw_usb_host.git v3.5.3)
    set(ST_USB_HOST_DIR "${st_usb_host_SOURCE_DIR}" PARENT_SCOPE)
endfunction()

function(tam_fetch_freertos)
    _tam_fetch(freertos_kernel https://github.com/FreeRTOS/FreeRTOS-Kernel.git V10.3.1-kernel-only)
    set(FREERTOS_DIR "${freertos_kernel_SOURCE_DIR}" PARENT_SCOPE)
endfunction()
