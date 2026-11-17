cmake_minimum_required(VERSION 3.21)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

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


project(trainman LANGUAGES C CXX ASM)

pico_sdk_init()

# --------------------------------------------------
# WIZnet W5500 driver
# --------------------------------------------------

set(WIZNET_DIR
    ${CMAKE_CURRENT_SOURCE_DIR}/third_party/ioLibrary_Driver
)

add_library(wiznet STATIC
    ${WIZNET_DIR}/Ethernet/wizchip_conf.c
    ${WIZNET_DIR}/Ethernet/socket.c
    ${WIZNET_DIR}/Ethernet/W5500/w5500.c


    # DHCP client
    ${WIZNET_DIR}/Internet/DHCP/dhcp.c
)

target_include_directories(wiznet PUBLIC
    ${WIZNET_DIR}/Ethernet
    ${WIZNET_DIR}/Ethernet/W5500


    # DHCP headers
    ${WIZNET_DIR}/Internet/DHCP
)

target_compile_definitions(wiznet PUBLIC
    _WIZCHIP_=5500
)

# --------------------------------------------------
# Application
# --------------------------------------------------

add_executable(trainman
  src/main.cpp
  src/w5500_ethernet.cpp
  src/semaphore.cpp
)

target_include_directories(trainman PRIVATE
    include
)

target_link_libraries(trainman PRIVATE
    pico_stdlib
    pico_time
    pico_sync
    pico_unique_id

    hardware_gpio
    hardware_pwm
    hardware_spi
    hardware_i2c
    hardware_uart
    hardware_adc
    hardware_irq
    hardware_watchdog

    wiznet
)

target_compile_options(trainman PRIVATE
    -Wall
    -Wextra
    -Wpedantic
)

# UART logging through the debug probe.
pico_enable_stdio_uart(trainman 1)

# Keep native USB available for other functionality.
pico_enable_stdio_usb(trainman 0)

# ELF, UF2, BIN, HEX, map file.
pico_add_extra_outputs(trainman)
