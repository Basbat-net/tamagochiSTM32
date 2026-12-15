# Shared helper for the setup.cmake of each CubeIDE project. Not meant to be run on its own.
#
# What it does: downloads (once, shallow git clones) the third-party code the projects need and copies the
# parts each project uses into <project>/Drivers and <project>/Middlewares, in the same layout STM32CubeMX generates.
# After that, STM32CubeIDE can open and build the project as if you had pressed "Generate Code".
#
# Needs: cmake >= 3.20, git, internet (first run only). Downloads are cached in <repo>/.deps/downloads
# (override with the TAM_DEPS_CACHE environment variable) and shared by the three projects.

cmake_minimum_required(VERSION 3.20)

# ---- Pinned versions: they match STM32Cube FW_F4 V1.28.3 plus the exact files the projects were first built with ----
set(DEP_HAL_URL      https://github.com/STMicroelectronics/stm32f4xx_hal_driver.git)  # STM32F4xx_HAL_Driver
set(DEP_HAL_TAG      v1.8.5)
set(DEP_CMSIS_DEV_URL https://github.com/STMicroelectronics/cmsis_device_f4.git)      # CMSIS/Device/ST/STM32F4xx
set(DEP_CMSIS_DEV_TAG v2.6.11)
set(DEP_CMSIS_URL    https://github.com/STMicroelectronics/cmsis_core.git)           # CMSIS/Include
set(DEP_CMSIS_TAG    v5.9.0)
set(DEP_USBH_URL     https://github.com/STMicroelectronics/stm32_mw_usb_host.git)     # STM32_USB_Host_Library
set(DEP_USBH_TAG     v3.5.3)
set(DEP_FREERTOS_URL https://github.com/FreeRTOS/FreeRTOS-Kernel.git)                 # Third_Party/FreeRTOS
set(DEP_FREERTOS_TAG V10.3.1-kernel-only)

get_filename_component(_HELPER_DIR "${CMAKE_CURRENT_LIST_DIR}" ABSOLUTE)
get_filename_component(_REPO_ROOT "${_HELPER_DIR}/../.." ABSOLUTE)
if(DEFINED ENV{TAM_DEPS_CACHE})
    set(_CACHE "$ENV{TAM_DEPS_CACHE}")
else()
    set(_CACHE "${_REPO_ROOT}/.deps/downloads")
endif()

find_program(GIT_EXE git)
if(NOT GIT_EXE)
    message(FATAL_ERROR "git not found. Install git and run again.")
endif()

# Copy a licence file if the upstream repo has one at that tag
function(_dep_copy_license src dest)
    if(EXISTS "${src}")
        file(COPY "${src}" DESTINATION "${dest}")
    endif()
endfunction()

# Clone <url> at <tag> into the cache (skipped if already there). Returns the folder in <out>.
function(_dep_fetch url tag out)
    get_filename_component(_n "${url}" NAME_WE)
    set(_dir "${_CACHE}/${_n}-${tag}")
    if(NOT EXISTS "${_dir}/.git")
        message(STATUS "Downloading ${_n} ${tag} ...")
        file(REMOVE_RECURSE "${_dir}")
        execute_process(COMMAND "${GIT_EXE}" clone --quiet --depth 1 --branch "${tag}" "${url}" "${_dir}"
                        RESULT_VARIABLE _rc ERROR_VARIABLE _err)
        if(NOT _rc EQUAL 0)
            file(REMOVE_RECURSE "${_dir}")
            message(FATAL_ERROR "Could not download ${url} (${tag}):\n${_err}")
        endif()
    else()
        message(STATUS "Using cached ${_n} ${tag}")
    endif()
    set(${out} "${_dir}" PARENT_SCOPE)
endfunction()

# cubeide_install_st_core(<project dir>)
#   Drivers/CMSIS/Include, Drivers/CMSIS/Device/ST/STM32F4xx/Include and Drivers/STM32F4xx_HAL_Driver/{Inc,Src}.
#   The HAL .c/.h files copied are the ones for the modules enabled in the project's Core/Inc/stm32f4xx_hal_conf.h
#   (same rule CubeMX uses), so adding a module in CubeMX only needs setup.cmake to be run again.
function(cubeide_install_st_core proj)
    _dep_fetch(${DEP_HAL_URL}        ${DEP_HAL_TAG}        hal)
    _dep_fetch(${DEP_CMSIS_DEV_URL}  ${DEP_CMSIS_DEV_TAG}  dev)
    _dep_fetch(${DEP_CMSIS_URL}      ${DEP_CMSIS_TAG}      core)

    set(d "${proj}/Drivers")
    file(REMOVE_RECURSE "${d}")

    # CMSIS core + device
    file(GLOB hdrs "${core}/Include/*.h")
    file(COPY ${hdrs} DESTINATION "${d}/CMSIS/Include")
    _dep_copy_license("${core}/LICENSE.txt" "${d}/CMSIS")
    foreach(f stm32f411xe.h stm32f4xx.h system_stm32f4xx.h)
        file(COPY "${dev}/Include/${f}" DESTINATION "${d}/CMSIS/Device/ST/STM32F4xx/Include")
    endforeach()
    _dep_copy_license("${dev}/LICENSE.md" "${d}/CMSIS/Device/ST/STM32F4xx")

    # HAL: modules enabled in the project's hal_conf
    set(conf "${proj}/Core/Inc/stm32f4xx_hal_conf.h")
    if(NOT EXISTS "${conf}")
        message(FATAL_ERROR "${conf} not found: is this the project folder?")
    endif()
    file(STRINGS "${conf}" lines REGEX "^#define[ \t]+HAL_[A-Z0-9_]+_MODULE_ENABLED")
    set(modules "")
    foreach(l IN LISTS lines)
        string(REGEX REPLACE "^#define[ \t]+HAL_([A-Z0-9_]+)_MODULE_ENABLED.*" "\\1" m "${l}")
        string(TOLOWER "${m}" m)
        list(APPEND modules ${m})
    endforeach()
    set(files stm32f4xx_hal)                       # always: core HAL
    foreach(m IN LISTS modules)
        list(APPEND files stm32f4xx_hal_${m} stm32f4xx_hal_${m}_ex)
        if(m STREQUAL "flash")
            list(APPEND files stm32f4xx_hal_flash_ramfunc)
        endif()
        if(m STREQUAL "hcd" OR m STREQUAL "pcd")
            list(APPEND files stm32f4xx_ll_usb)    # USB low-level driver
        endif()
    endforeach()
    list(REMOVE_DUPLICATES files)

    set(h "${d}/STM32F4xx_HAL_Driver")
    foreach(f IN LISTS files)
        if(EXISTS "${hal}/Src/${f}.c")
            file(COPY "${hal}/Src/${f}.c" DESTINATION "${h}/Src")
        endif()
    endforeach()
    # every HAL header (small, harmless; only the enabled ones are included by hal_conf.h)
    file(GLOB hdrs "${hal}/Inc/*.h")
    list(FILTER hdrs EXCLUDE REGEX "_template\\.h$")
    file(COPY ${hdrs} DESTINATION "${h}/Inc")
    file(COPY "${hal}/Inc/Legacy" DESTINATION "${h}/Inc")
    _dep_copy_license("${hal}/LICENSE.md" "${h}")

    list(JOIN modules " " mods)
    message(STATUS "Drivers/: CMSIS ${DEP_CMSIS_TAG}, device ${DEP_CMSIS_DEV_TAG}, HAL ${DEP_HAL_TAG} (modules: ${mods})")
endfunction()

# cubeide_install_usb_host(<project dir>)  ->  Middlewares/ST/STM32_USB_Host_Library (Core + CDC class)
function(cubeide_install_usb_host proj)
    _dep_fetch(${DEP_USBH_URL} ${DEP_USBH_TAG} usb)
    set(m "${proj}/Middlewares/ST/STM32_USB_Host_Library")
    file(REMOVE_RECURSE "${m}")
    foreach(sub Core/Inc Core/Src Class/CDC/Inc Class/CDC/Src)
        file(GLOB fs "${usb}/${sub}/*")
        list(FILTER fs EXCLUDE REGEX "_template\\.[ch]$")
        get_filename_component(_p "${sub}" DIRECTORY)
        file(COPY ${fs} DESTINATION "${m}/${sub}")
    endforeach()
    _dep_copy_license("${usb}/LICENSE.md" "${m}")
    message(STATUS "Middlewares/: USB Host ${DEP_USBH_TAG} (Core + CDC)")
endfunction()

# cubeide_install_freertos(<project dir>)  ->  Middlewares/Third_Party/FreeRTOS (kernel, ARM_CM4F port, heap_4)
function(cubeide_install_freertos proj)
    _dep_fetch(${DEP_FREERTOS_URL} ${DEP_FREERTOS_TAG} rtos)
    set(m "${proj}/Middlewares/Third_Party/FreeRTOS")
    file(REMOVE_RECURSE "${m}")
    foreach(f event_groups list queue stream_buffer tasks timers)
        file(COPY "${rtos}/${f}.c" DESTINATION "${m}/Source")
    endforeach()
    file(GLOB hs "${rtos}/include/*.h")
    file(COPY ${hs} DESTINATION "${m}/Source/include")
    file(COPY "${rtos}/portable/GCC/ARM_CM4F/port.c" "${rtos}/portable/GCC/ARM_CM4F/portmacro.h"
         DESTINATION "${m}/Source/portable/GCC/ARM_CM4F")
    file(COPY "${rtos}/portable/MemMang/heap_4.c" DESTINATION "${m}/Source/portable/MemMang")
    _dep_copy_license("${rtos}/LICENSE" "${m}")
    message(STATUS "Middlewares/: FreeRTOS kernel ${DEP_FREERTOS_TAG} (ARM_CM4F, heap_4)")
endfunction()

# cubeide_setup_workspace(<project dir>)
#   Imports the project IN PLACE into a STM32CubeIDE workspace (created if needed). The project folder is not copied or
#   moved, so it stays in git as usual; the workspace lives outside the repo. Options, as -D before -P:
#     -DWORKSPACE=<dir>   default ~/cubeide_workspace_tamagotchi (shared by the three projects)
#     -DCUBEIDE=<path>    the stm32cubeide executable (or env CUBEIDE); found automatically under ~/st or /opt/st
#     -DBUILD=ON          also build the Debug configuration as a check
function(cubeide_setup_workspace proj)
    if(NOT WORKSPACE)
        # Outside the repo (Eclipse refuses a workspace inside the project it contains).
        set(WORKSPACE "$ENV{HOME}/cubeide_workspace_tamagotchi")
    endif()
    if(NOT CUBEIDE AND DEFINED ENV{CUBEIDE})
        set(CUBEIDE "$ENV{CUBEIDE}")
    endif()
    if(NOT CUBEIDE)
        file(GLOB cands "$ENV{HOME}/st/stm32cubeide_*/stm32cubeide" "/opt/st/stm32cubeide_*/stm32cubeide")
        list(SORT cands)
        list(REVERSE cands)                        # newest first
        if(cands)
            list(GET cands 0 CUBEIDE)
        endif()
    endif()
    if(NOT CUBEIDE OR NOT EXISTS "${CUBEIDE}")
        message(WARNING "STM32CubeIDE not found, workspace not created. Dependencies are in place: import the folder "
                        "by hand, or run again with -DCUBEIDE=/path/to/stm32cubeide")
        return()
    endif()

    # project name inside CubeIDE = first <name> of its .project file
    file(STRINGS "${proj}/.project" _l REGEX "<name>" LIMIT_COUNT 1)
    string(REGEX REPLACE ".*<name>([^<]*)</name>.*" "\\1" name "${_l}")

    set(args --launcher.suppressErrors -nosplash
             -application org.eclipse.cdt.managedbuilder.core.headlessbuild -data "${WORKSPACE}")
    set(todo OFF)
    if(EXISTS "${WORKSPACE}/.metadata/.plugins/org.eclipse.core.resources/.projects/${name}")
        message(STATUS "${name}: already in the workspace ${WORKSPACE}")
    else()
        list(APPEND args -import "${proj}")
        set(todo ON)
    endif()
    if(BUILD)
        list(APPEND args -build "${name}/Debug")
        set(todo ON)
    endif()
    if(todo)
        message(STATUS "STM32CubeIDE workspace ${WORKSPACE}: ${name}")
        execute_process(COMMAND "${CUBEIDE}" ${args} RESULT_VARIABLE rc)
        if(NOT rc EQUAL 0)
            message(FATAL_ERROR "CubeIDE exited with code ${rc} (is the workspace open in the CubeIDE window? close it and retry)")
        endif()
    endif()
    message(STATUS "")
    message(STATUS "==============================================================================")
    message(STATUS " Ready: ${name}")
    message(STATUS "   Project (stays in the repo): ${proj}")
    message(STATUS "   CubeIDE workspace created at: ${WORKSPACE}")
    message(STATUS " In STM32CubeIDE: File > Switch Workspace > Other... and pick that workspace folder.")
    message(STATUS "==============================================================================")
endfunction()
