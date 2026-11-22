
#pragma once

#include <array>
#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string_view>

#include "pico/stdlib.h"
#include "hardware/i2c.h"

class SSD1306 {
public:
    static constexpr int WIDTH = 128;
    static constexpr int HEIGHT = 32;
    static constexpr int PAGES = HEIGHT / 8;
    static constexpr int BUFFER_SIZE = WIDTH * PAGES;

    explicit SSD1306(
        i2c_inst_t* bus,
        uint8_t address = 0x3C
    )
        : bus_(bus),
          address_(address)
    {
        tx_[0] = 0x40;
    }

    bool init()
    {
        sleep_ms(100);

        const uint8_t commands[] = {
            0x00,       // I2C command control byte

            0xAE,       // Display OFF
            0xD5, 0x80, // Clock divider
            0xA8, 0x1F, // Multiplex ratio: 32 rows
            0xD3, 0x00, // Display offset
            0x40,       // Start line = 0

            0x8D, 0x14, // Enable charge pump
            0x20, 0x00, // Horizontal addressing

            0xA1,       // Segment remap
            0xC8,       // Reverse COM scan direction
            0xDA, 0x02, // COM configuration for 128x32

            0x81, 0x8F, // Contrast
            0xD9, 0xF1, // Precharge period
            0xDB, 0x40, // VCOMH deselect level

            0xA4,       // Display follows RAM
            0xA6,       // Normal, not inverted
            0x2E        // Disable scrolling
        };

        if (!write(commands, sizeof(commands))) {
            return false;
        }

        clear();

        if (!show()) {
            return false;
        }

        const uint8_t on[] = {0x00, 0xAF};
        return write(on, sizeof(on));
    }

    void clear()
    {
        std::fill(tx_.begin() + 1, tx_.end(), 0);
    }

    void fill()
    {
        std::fill(tx_.begin() + 1, tx_.end(), 0xFF);
    }

    void pixel(int x, int y, bool on = true)
    {
        if (x < 0 || x >= WIDTH ||
            y < 0 || y >= HEIGHT) {
            return;
        }

        const size_t index =
            1 + x + (y / 8) * WIDTH;

        const uint8_t mask = 1u << (y % 8);

        if (on) {
            tx_[index] |= mask;
        } else {
            tx_[index] &= ~mask;
        }
    }

    void hline(int x, int y, int width)
    {
        for (int i = 0; i < width; ++i) {
            pixel(x + i, y);
        }
    }

    void vline(int x, int y, int height)
    {
        for (int i = 0; i < height; ++i) {
            pixel(x, y + i);
        }
    }

    void rect(int x, int y, int width, int height)
    {
        if (width <= 0 || height <= 0) {
            return;
        }

        hline(x, y, width);
        hline(x, y + height - 1, width);
        vline(x, y, height);
        vline(x + width - 1, y, height);
    }

    void fillRect(
        int x, int y,
        int width, int height,
        bool on = true
    )
    {
        for (int dy = 0; dy < height; ++dy) {
            for (int dx = 0; dx < width; ++dx) {
                pixel(x + dx, y + dy, on);
            }
        }
    }

    void character(int x, int y, char c)
    {
        const auto glyph = getGlyph(c);

        for (int col = 0; col < 5; ++col) {
            for (int row = 0; row < 7; ++row) {
                const bool on =
                    (glyph[col] >> row) & 1u;

                pixel(x + col, y + row, on);
            }
        }

        // One blank column between characters
        for (int row = 0; row < 7; ++row) {
            pixel(x + 5, y + row, false);
        }
    }

    void text(
        int x,
        int y,
        std::string_view str
    )
    {
        const int startX = x;

        for (char c : str) {
            if (c == '\n') {
                x = startX;
                y += 8;
                continue;
            }

            character(x, y, c);
            x += 6;
        }
    }

    bool show()
    {
        // Set addressing window to entire screen
        const uint8_t commands[] = {
            0x00,
            0x21, 0, WIDTH - 1,
            0x22, 0, PAGES - 1
        };

        if (!write(commands, sizeof(commands))) {
            return false;
        }

        // First byte is 0x40 (data).
        // Remaining 512 bytes are display RAM.
        return write(tx_.data(), tx_.size());
    }

    bool contrast(uint8_t value)
    {
        const uint8_t commands[] = {
            0x00, 0x81, value
        };

        return write(commands, sizeof(commands));
    }

    bool power(bool on)
    {
        const uint8_t commands[] = {
            0x00,
            static_cast<uint8_t>(on ? 0xAF : 0xAE)
        };

        return write(commands, sizeof(commands));
    }

    bool invert(bool enabled)
    {
        const uint8_t commands[] = {
            0x00,
            static_cast<uint8_t>(
                enabled ? 0xA7 : 0xA6
            )
        };

        return write(commands, sizeof(commands));
    }

private:
    i2c_inst_t* bus_;
    uint8_t address_;

    // Byte 0: I2C data control byte
    // Bytes 1..512: framebuffer
    std::array<uint8_t, BUFFER_SIZE + 1> tx_{};

    bool write(const uint8_t* data, size_t size)
    {
        const int result = i2c_write_timeout_us(
            bus_,
            address_,
            data,
            size,
            false,      // Send STOP
            100'000     // 100 ms timeout
        );

        return result == static_cast<int>(size);
    }

    using Glyph = std::array<uint8_t, 5>;

    static Glyph getGlyph(char c)
    {
        // Lowercase rendered as uppercase.
        if (c >= 'a' && c <= 'z') {
            c -= 'a' - 'A';
        }

        static constexpr Glyph letters[] = {
            {0x7E,0x11,0x11,0x11,0x7E}, // A
            {0x7F,0x49,0x49,0x49,0x36}, // B
            {0x3E,0x41,0x41,0x41,0x22}, // C
            {0x7F,0x41,0x41,0x22,0x1C}, // D
            {0x7F,0x49,0x49,0x49,0x41}, // E
            {0x7F,0x09,0x09,0x09,0x01}, // F
            {0x3E,0x41,0x49,0x49,0x7A}, // G
            {0x7F,0x08,0x08,0x08,0x7F}, // H
            {0x00,0x41,0x7F,0x41,0x00}, // I
            {0x20,0x40,0x41,0x3F,0x01}, // J
            {0x7F,0x08,0x14,0x22,0x41}, // K
            {0x7F,0x40,0x40,0x40,0x40}, // L
            {0x7F,0x02,0x0C,0x02,0x7F}, // M
            {0x7F,0x04,0x08,0x10,0x7F}, // N
            {0x3E,0x41,0x41,0x41,0x3E}, // O
            {0x7F,0x09,0x09,0x09,0x06}, // P
            {0x3E,0x41,0x51,0x21,0x5E}, // Q
            {0x7F,0x09,0x19,0x29,0x46}, // R
            {0x46,0x49,0x49,0x49,0x31}, // S
            {0x01,0x01,0x7F,0x01,0x01}, // T
            {0x3F,0x40,0x40,0x40,0x3F}, // U
            {0x1F,0x20,0x40,0x20,0x1F}, // V
            {0x3F,0x40,0x38,0x40,0x3F}, // W
            {0x63,0x14,0x08,0x14,0x63}, // X
            {0x07,0x08,0x70,0x08,0x07}, // Y
            {0x61,0x51,0x49,0x45,0x43}  // Z
        };

        static constexpr Glyph digits[] = {
            {0x3E,0x51,0x49,0x45,0x3E}, // 0
            {0x00,0x42,0x7F,0x40,0x00}, // 1
            {0x42,0x61,0x51,0x49,0x46}, // 2
            {0x21,0x41,0x45,0x4B,0x31}, // 3
            {0x18,0x14,0x12,0x7F,0x10}, // 4
            {0x27,0x45,0x45,0x45,0x39}, // 5
            {0x3C,0x4A,0x49,0x49,0x30}, // 6
            {0x01,0x71,0x09,0x05,0x03}, // 7
            {0x36,0x49,0x49,0x49,0x36}, // 8
            {0x06,0x49,0x49,0x29,0x1E}  // 9
        };

        if (c >= 'A' && c <= 'Z') {
            return letters[c - 'A'];
        }

        if (c >= '0' && c <= '9') {
            return digits[c - '0'];
        }

        switch (c) {
            case ' ':
                return {0,0,0,0,0};
            case '.':
                return {0,0x60,0x60,0,0};
            case ':':
                return {0,0x36,0x36,0,0};
            case '-':
                return {0x08,0x08,0x08,0x08,0x08};
            case '/':
                return {0x20,0x10,0x08,0x04,0x02};
            case '_':
                return {0x40,0x40,0x40,0x40,0x40};
            case '!':
                return {0,0,0x5F,0,0};
            case '+':
                return {0x08,0x08,0x3E,0x08,0x08};
            default:
                return {0x02,0x01,0x51,0x09,0x06};
        }
    }
};
