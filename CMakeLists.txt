
cmake_minimum_required(VERSION 3.21)

# --------------------------------------------------
# Platform selection
# --------------------------------------------------

set(TRAINMAN_TARGET "host" CACHE STRING
    "Trainman build target: host or firmware"
)

set_property(
    CACHE TRAINMAN_TARGET
    PROPERTY STRINGS host firmware
)

# --------------------------------------------------
# Toolchain configuration
# Must happen before project()
# --------------------------------------------------

if(TRAINMAN_TARGET STREQUAL "firmware")

    set(PICO_BOARD pico2 CACHE STRING "Pico board")


    include(
        "${PICO_SDK_PATH}/external/pico_sdk_import.cmake"
            RESULT_VARIABLE IMPORT_RESULT
        )
        
        message(STATUS "Import file: ${IMPORT_RESULT}")
        message(STATUS "SDK path: ${PICO_SDK_PATH}")
        message(STATUS "SDK init file: ${PICO_SDK_INIT_CMAKE_FILE}")
        
        if(COMMAND pico_sdk_init)
            message(STATUS "pico_sdk_init IS DEFINED")
        else()
            message(FATAL_ERROR "pico_sdk_init IS NOT DEFINED")
        endif()
        
elseif(NOT TRAINMAN_TARGET STREQUAL "host")

    message(FATAL_ERROR
        "Unknown TRAINMAN_TARGET: ${TRAINMAN_TARGET}"
    )

endif()

# --------------------------------------------------
# Project configuration
# --------------------------------------------------

project(trainman
    VERSION 0.1.0
    LANGUAGES C CXX ASM
)

set(CMAKE_C_STANDARD 11)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# --------------------------------------------------
# Platform initialization
# --------------------------------------------------

if(TRAINMAN_TARGET STREQUAL "firmware")
    pico_sdk_init()
else()
    include(CTest)
endif()

# --------------------------------------------------
# Shared code
# --------------------------------------------------

add_subdirectory(common)
add_subdirectory(module_control)

# --------------------------------------------------
# Platform-specific targets
# --------------------------------------------------

if(TRAINMAN_TARGET STREQUAL "firmware")

    add_subdirectory(firmware)

elseif(TRAINMAN_TARGET STREQUAL "host")

    add_subdirectory(host)
    add_subdirectory(test)

endif()