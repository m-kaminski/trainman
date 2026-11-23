
#pragma once

#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "display.h"
#include "pico/stdlib.h"
#include "hardware/i2c.h"

class ssd1306 : public trainman::display
{
public:
    static constexpr int WIDTH = 128;
    static constexpr int HEIGHT = 32;
    static constexpr int PAGES = HEIGHT / 8;
    static constexpr int BUFFER_SIZE = WIDTH * PAGES;

    ssd1306(
        i2c_inst_t *bus,
        uint8_t address = 0x3C);

    bool init();
    void clear();

    void fill();

    void pixel(int x, int y, bool on = true);

    bool show();
    bool contrast(uint8_t value);

    bool power(bool on);
    bool invert(bool enabled);

private:
    i2c_inst_t *bus_;
    uint8_t address_;

    // Byte 0: I2C data control byte
    // Bytes 1..512: framebuffer
    std::array<uint8_t, BUFFER_SIZE + 1> tx_{};

    bool write(const uint8_t *data, size_t size);
};
