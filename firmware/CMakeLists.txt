
# firmware/CMakeLists.txt

# --------------------------------------------------
# WIZnet Ethernet driver
# --------------------------------------------------

set(WIZNET_DIR
    ${PROJECT_SOURCE_DIR}/third_party/ioLibrary_Driver
)

add_library(wiznet STATIC
    ${WIZNET_DIR}/Ethernet/wizchip_conf.c
    ${WIZNET_DIR}/Ethernet/socket.c
    ${WIZNET_DIR}/Ethernet/W5500/w5500.c
    ${WIZNET_DIR}/Internet/DHCP/dhcp.c
)

target_include_directories(wiznet PUBLIC
    ${WIZNET_DIR}/Ethernet
    ${WIZNET_DIR}/Ethernet/W5500
    ${WIZNET_DIR}/Internet/DHCP
)

target_compile_definitions(wiznet PUBLIC
    _WIZCHIP_=5500
)

# --------------------------------------------------
# Trainman firmware
# --------------------------------------------------

add_executable(trainman_firmware
    src/main.cpp
    src/w5500_ethernet_server.cpp
    src/ssd1306.cpp
    src/mcp23017.cpp
)

target_include_directories(trainman_firmware PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(trainman_firmware PRIVATE
    trainman_common
    module_control

    pico_stdlib
    pico_unique_id
    hardware_spi
    hardware_i2c

    wiznet
)

# UART serial logging
pico_enable_stdio_usb(trainman_firmware 0)
pico_enable_stdio_uart(trainman_firmware 1)
# Generate ELF, UF2 and other firmware outputs.
pico_add_extra_outputs(trainman_firmware)

# --------------------------------------------------
# Display Test
# --------------------------------------------------


add_executable(display_test
    src/display_test.cpp
    src/ssd1306.cpp
)

target_include_directories(display_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(display_test PRIVATE
    pico_stdlib
    hardware_i2c
    trainman_common
)

pico_enable_stdio_usb(display_test 0)
pico_enable_stdio_uart(display_test 1)
pico_add_extra_outputs(display_test)

# --------------------------------------------------
# detector Test
# --------------------------------------------------


add_executable(detector_test
    src/detector_test.cpp
)

target_include_directories(detector_test PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/include
)

target_link_libraries(detector_test PRIVATE
    pico_stdlib
    hardware_i2c
    trainman_common
)

pico_enable_stdio_usb(detector_test 0)
pico_enable_stdio_uart(detector_test 1)

pico_add_extra_outputs(detector_test)