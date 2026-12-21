#pragma once

#include <cstdint>


#include "hardware/i2c.h"
class mcp23017 {
public:
    mcp23017(i2c_inst_t* bus, uint8_t address);

    // Direction Mask:
    // 0x0000 = All pins as outputs
    // 0xffff = All pins as inputs
    // 0xff00 = Bank A outputs, bank B inputs
    // 0x00ff = Bank A inputs, bank B outputs
    // Pullup mask:
    // bit 1 = pullup
    // Initial outputs
    // Bit 1 = high
    // Bit 0 = low
    bool init(
        uint16_t direction_mask = 0xffff,
        uint16_t pullup_mask = 0x0000,
        uint16_t initial_outputs = 0x0000
    );

    bool set_direction(uint16_t mask);
    bool set_pullups(uint16_t mask);
    bool set_input_polarity(uint16_t mask);

    bool set_pin_direction(uint8_t pin, bool input);

    bool write_pin(uint8_t pin, bool value);
    bool read_pin(uint8_t pin, bool& value);

    bool write_port(uint16_t value);
    bool read_port(uint16_t& value);

    bool update_outputs(uint16_t mask, uint16_t value);

private:
    bool write_register(uint8_t reg, uint8_t value);
    bool write_register16(uint8_t reg, uint16_t value);
    bool read_register16(uint8_t reg, uint16_t& value);

    i2c_inst_t* bus_;
    uint8_t address_;

    static constexpr uint32_t timeout_us = 50000;

    // Register addresses for IOCON.BANK = 0.
    static constexpr uint8_t iodir   = 0x00;
    static constexpr uint8_t ipol    = 0x02;
    static constexpr uint8_t gpinten = 0x04;
    static constexpr uint8_t iocon   = 0x0a;
    static constexpr uint8_t gppu    = 0x0c;
    static constexpr uint8_t gpio    = 0x12;
    static constexpr uint8_t olat    = 0x14;
};