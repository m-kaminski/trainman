#include "mcp23017.h"
#include "logger.h"

mcp23017::mcp23017(
    i2c_inst_t *bus,
    uint8_t address) : bus_(bus), address_(address)
{
}

bool mcp23017::write_register(
    uint8_t reg,
    uint8_t value)
{
    // First byte selects the MCP23017 register.
    // Second byte specifies its new contents.
    const uint8_t data[] = {reg, value};

    // Transmit both bytes over the I2C bus.
    // false: generate STOP after transmission.
    // timeout_us: limit the duration of the operation.
    const int result = i2c_write_timeout_us(
        bus_,
        address_,
        data,
        sizeof(data),
        false,
        timeout_us);

    // SDK returns number of bytes transmitted,
    // or a negative error code on failure.
    return result == static_cast<int>(sizeof(data));
}

bool mcp23017::write_register16(
    uint8_t reg,
    uint16_t value)
{

    const uint8_t data[] = {
        reg,
        static_cast<uint8_t>(value & 0xff),
        static_cast<uint8_t>(value >> 8)
    };

    // Transmit register address and two data bytes.
    // false: generate STOP after the transaction.
    const int result = i2c_write_timeout_us(
        bus_,
        address_,
        data,
        sizeof(data),
        false,
        timeout_us
    );

    printf(
        "write_register16(0x%02x, 0x%04x): %d\n",
        static_cast<unsigned>(reg),
        static_cast<unsigned>(value),
        result
    );

    return result == static_cast<int>(sizeof(data));
}

   bool mcp23017::read_register16(
    uint8_t reg,
    uint16_t& value
) {
    uint8_t data[2] = {};

    const uint64_t start_us = time_us_64();

    // Select the internal MCP23017 register.
    // true: retain control of the I2C bus,
    // allowing a repeated START for the read.
    const int written = i2c_write_timeout_us(
        bus_,
        address_,
        &reg,
        1,
        true,
        timeout_us
    );

    const uint64_t selected_us = time_us_64();

    if (written != 1) {
        printf(
            "[MCP23017 0x%02x] "
            "READ reg=0x%02x SELECT FAILED: "
            "result=%d elapsed=%llu us\n",
            static_cast<unsigned>(address_),
            static_cast<unsigned>(reg),
            written,
            static_cast<unsigned long long>(
                selected_us - start_us
            )
        );

        return false;
    }

    // Read two consecutive registers.
    // First byte: bank A.
    // Second byte: bank B.
    // false: generate STOP after reception.
    const int received = i2c_read_timeout_us(
        bus_,
        address_,
        data,
        sizeof(data),
        false,
        timeout_us
    );

    const uint64_t finished_us = time_us_64();

    if (received != static_cast<int>(sizeof(data))) {
        printf(
            "[MCP23017 0x%02x] "
            "READ reg=0x%02x RECEIVE FAILED: "
            "result=%d elapsed=%llu us\n",
            static_cast<unsigned>(address_),
            static_cast<unsigned>(reg),
            received,
            static_cast<unsigned long long>(
                finished_us - selected_us
            )
        );

        return false;
    }

    // Assemble the two bytes explicitly.
    // Independent of native CPU endianness.
    value = static_cast<uint16_t>(data[0]) |
            (static_cast<uint16_t>(data[1]) << 8);

    printf(
        "[MCP23017 0x%02x] "
        "READ reg=0x%02x SUCCESS: "
        "A=0x%02x B=0x%02x value=0x%04x "
        "select=%llu us receive=%llu us\n",
        static_cast<unsigned>(address_),
        static_cast<unsigned>(reg),
        static_cast<unsigned>(data[0]),
        static_cast<unsigned>(data[1]),
        static_cast<unsigned>(value),
        static_cast<unsigned long long>(
            selected_us - start_us
        ),
        static_cast<unsigned long long>(
            finished_us - selected_us
        )
    );

    return true;
}

bool mcp23017::init(
    uint16_t direction_mask,
    uint16_t pullup_mask,
    uint16_t initial_outputs)
{

    // Assumes BANK=0, as established by hardware
    // reset and maintained by this driver.
    //
    // IOCON = 0x00:
    // BANK   = 0: interleaved A/B register addresses.
    // MIRROR = 0: separate interrupt outputs.
    // SEQOP  = 0: automatic register advancement.
    // DISSLW = 0: slew rate control enabled.
    // ODR    = 0: push-pull interrupt outputs.
    // INTPOL = 0: active-low interrupt outputs.
    if (!write_register(iocon, 0x00))
    {
        trainman::log_error << "Failed Bank IOCON" << std::endl;

        return false;
    }

    // IODIR: temporarily configure all 16 pins
    // as high-impedance inputs.
    if (!write_register16(iodir, 0xffff))
    {
        trainman::log_error << "Failed Initial register write" << std::endl;

        return false;
    }

    // GPINTEN: disable interrupt generation
    // on all pins. We will use polling instead.
    if (!write_register16(gpinten, 0x0000))
    {
        trainman::log_error << "Failed Disable Interrupt" << std::endl;

        return false;
    }

    // IPOL: disable input polarity inversion.
    // Logical values represent actual pin levels.
    if (!write_register16(ipol, 0x0000))
    {
        trainman::log_error << "Failed Disable Polarity Inversion" << std::endl;

        return false;
    }

    // OLAT: preload the desired output states
    // BEFORE enabling any pins as outputs.
    // This minimizes unwanted startup transitions.
    if (!write_register16(olat, initial_outputs))
    {
        trainman::log_error << "Failed Olat Preload" << std::endl;

        return false;
    }

    // GPPU: enable weak internal pull-up resistors
    // on the selected input pins.
    if (!write_register16(gppu, pullup_mask))
    {
        trainman::log_error << "Failed Internal pull up setup" << std::endl;

        return false;
    }

    // IODIR: apply final pin directions.
    // A set bit means INPUT.
    // A cleared bit means OUTPUT.
    if (!write_register16(iodir, direction_mask))
    {
        trainman::log_error << "Failed Final Pin Direction" << std::endl;

        return false;
    }
    return true;
}

bool mcp23017::set_direction(uint16_t mask)
{
    // IODIR controls the direction of each pin.
    // 1 = input, 0 = output.
    return write_register16(iodir, mask);
}

bool mcp23017::set_pullups(uint16_t mask)
{
    // GPPU enables the internal pull-up resistor
    // for every input pin whose bit is set.
    return write_register16(gppu, mask);
}

bool mcp23017::set_input_polarity(uint16_t mask)
{
    // IPOL inverts the reported GPIO input value
    // for every input pin whose bit is set.
    // Useful for active-low detection circuits.
    return write_register16(ipol, mask);
}

bool mcp23017::set_pin_direction(
    uint8_t pin,
    bool input)
{
    if (pin >= 16)
    {
        return false;
    }

    uint16_t direction = 0;

    // Read existing directions so that changing
    // one pin does not disturb the other 15.
    if (!read_register16(iodir, direction))
    {
        return false;
    }

    const uint16_t mask = 1u << pin;

    if (input)
    {
        direction |= mask;
    }
    else
    {
        direction &= ~mask;
    }

    // Write modified direction register.
    return write_register16(iodir, direction);
}

bool mcp23017::write_port(uint16_t value)
{
    // OLAT stores the commanded output state.
    // Only pins configured as outputs will
    // physically drive these logic levels.
    return write_register16(olat, value);
}

bool mcp23017::read_port(uint16_t &value)
{
    // GPIO returns the actual logic level
    // observed at each of the physical pins,
    // subject to the IPOL configuration.
    return read_register16(gpio, value);
}

bool mcp23017::update_outputs(
    uint16_t mask,
    uint16_t value)
{
    uint16_t outputs = 0;

    // Read the output latch, NOT the physical pins.
    // We want to preserve the commanded state
    // of every output not included in the mask.
    if (!read_register16(olat, outputs))
    {
        return false;
    }

    // Clear selected bits and apply their new values.
    outputs = (outputs & ~mask) | (value & mask);

    // Update the output latches for both banks.
    return write_register16(olat, outputs);
}

bool mcp23017::write_pin(uint8_t pin, bool value)
{
    if (pin >= 16)
    {
        return false;
    }

    const uint16_t mask = 1u << pin;

    // Modify only the selected output pin.
    return update_outputs(mask, value ? mask : 0);
}

bool mcp23017::read_pin(uint8_t pin, bool &value)
{
    if (pin >= 16)
    {
        return false;
    }

    uint16_t inputs = 0;

    // Read all physical GPIO pin states.
    if (!read_port(inputs))
    {
        return false;
    }

    // Extract the bit corresponding to this pin.
    value = (inputs & (1u << pin)) != 0;

    return true;
}