#include "ssd1306.h"
#include "logger.h"
ssd1306::ssd1306(
    i2c_inst_t *bus,
    uint8_t address)
    : bus_(bus),
      address_(address)
{
    tx_[0] = 0x40;
}

bool ssd1306::init()
{
    sleep_ms(100);

    const uint8_t commands[] = {
        0x00, // I2C command control byte

        0xAE,       // Display OFF
        0xD5, 0x80, // Clock divider
        0xA8, 0x3F, // Multiplex ratio: 64 rows
        0xD3, 0x00, // Display offset
        0x40,       // Start line = 0

        0x8D, 0x14, // Enable charge pump
        0x20, 0x00, // Horizontal addressing

        0xA1,       // Segment remap
        0xC8,       // Reverse COM scan direction
        0xDA, 0x12, // COM configuration for 128x64

        0x81, 0x8F, // Contrast
        0xD9, 0xF1, // Precharge period
        0xDB, 0x40, // VCOMH deselect level

        0xA4, // Display follows RAM
        0xA6, // Normal, not inverted
        0x2E  // Disable scrolling
    };

    if (!write(commands, sizeof(commands)))
    {
      trainman::log_error << "Failed initial setup command" << std::endl;
        return false;
    }

    clear();

    if (!show())
    {
      trainman::log_error << "Failed initial show command" << std::endl;
        return false;
    }

    const uint8_t on[] = {0x00, 0xAF};
    if (!write(on, sizeof(on)))
      {
      trainman::log_error << "Failed initial on command" << std::endl;
        return false;

      }
      trainman::log_debug << "Display Init Finished" << std::endl;
    return true;
}

void ssd1306::clear()
{
    std::fill(tx_.begin() + 1, tx_.end(), 0);
}

void ssd1306::fill()
{
    std::fill(tx_.begin() + 1, tx_.end(), 0xFF);
}

void ssd1306::pixel(int x, int y, bool on)
{
    if (x < 0 || x >= WIDTH ||
        y < 0 || y >= HEIGHT)
    {
        return;
    }

    const size_t index =
        1 + x + (y / 8) * WIDTH;

    const uint8_t mask = 1u << (y % 8);

    if (on)
    {
        tx_[index] |= mask;
    }
    else
    {
        tx_[index] &= ~mask;
    }
}

bool ssd1306::show()
{
    // Set addressing window to entire screen
    const uint8_t commands[] = {
        0x00,
        0x21, 0, WIDTH - 1,
        0x22, 0, PAGES - 1};

    if (!write(commands, sizeof(commands)))
    {
        return false;
    }

    // First byte is 0x40 (data).
    // Remaining 512 bytes are display RAM.
    return write(tx_.data(), tx_.size());
}

bool ssd1306::contrast(uint8_t value)
{
    const uint8_t commands[] = {
        0x00, 0x81, value};

    return write(commands, sizeof(commands));
}

bool ssd1306::power(bool on)
{
    const uint8_t commands[] = {
        0x00,
        static_cast<uint8_t>(on ? 0xAF : 0xAE)};

    return write(commands, sizeof(commands));
}

bool ssd1306::invert(bool enabled)
{
    const uint8_t commands[] = {
        0x00,
        static_cast<uint8_t>(
            enabled ? 0xA7 : 0xA6)};

    return write(commands, sizeof(commands));
}
bool ssd1306::write(const uint8_t *data, size_t size)
{
    const int result = i2c_write_timeout_us(
        bus_,
        address_,
        data,
        size,
        false,  // Send STOP
        100'000 // 100 ms timeout
    );

    return result == static_cast<int>(size);
}
