#pragma once

#include "hardware/spi.h"

namespace board {

// UART0: reserved for debug logging.
inline constexpr unsigned uart_tx = 0;
inline constexpr unsigned uart_rx = 1;

// W5500 on SPI0.
inline constexpr unsigned eth_miso = 16;
inline constexpr unsigned eth_cs   = 17;
inline constexpr unsigned eth_sck  = 18;
inline constexpr unsigned eth_mosi = 19;
inline constexpr unsigned eth_reset = 20;
inline constexpr unsigned eth_irq   = 21;

inline auto* const eth_spi = spi0;

// Conservative initial SPI clock.
inline constexpr unsigned eth_spi_hz = 10'000'000;

// Optional I2C bus for GPIO/PWM expanders.
inline constexpr unsigned i2c_sda = 4;
inline constexpr unsigned i2c_scl = 5;

// Train occupancy sensors.
inline constexpr unsigned occupancy_a = 6;
inline constexpr unsigned occupancy_b = 7;

// Crossing barrier servo outputs.
inline constexpr unsigned barrier_a = 8;
inline constexpr unsigned barrier_b = 9;

// Three-aspect signal.
inline constexpr unsigned signal_red    = 10;
inline constexpr unsigned signal_yellow = 11;
inline constexpr unsigned signal_green  = 12;

} // namespace board
