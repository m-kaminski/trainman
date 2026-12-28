#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>
#include "version.h"
#include "module.h"
#include "logger.h"
#include "hardware/i2c.h"

#include "ssd1306.h"
#include "mcp23017.h"

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "w5500_ethernet_server.h"
#include "train_semaphore.h"
#include "module_control.h"
#include "hardware/uart.h"

constexpr uint SDA_PIN_I2C1 = 2;
constexpr uint SCL_PIN_I2C1 = 3;

constexpr uint SDA_PIN_I2C0 = 4;
constexpr uint SCL_PIN_I2C0 = 5;

class watchdog_timer_pico : public trainman::module_control::watchdog_timer
{
public:
    watchdog_timer_pico(uint32_t timeout_ms)
        : watchdog_timer(timeout_ms)
    {
        watchdog_enable(timeout_ms, true);
    }

    void update()
    {
        watchdog_update();
    }
};

class time_abstraction_pico : public trainman::module_control::time_abstraction
{
public:
    uint32_t wait_ms(uint32_t timespan_ms)
    {
        sleep_ms(timespan_ms);
        return timespan_ms;
    }
};

class aztrax_ir_detector : public trainman::module_control::occupancy_detector
{
public:
    aztrax_ir_detector(mcp23017 *_expander, uint8_t &_gp_pin) : gp_pin(_gp_pin), expander(_expander)
    {
    }
    virtual bool probe() const
    {

        bool occupied = true;
        bool read_res = expander->read_pin(gp_pin, occupied);
        if (!read_res)
        {
            trainman::log_error << "Failed to read GP Pin" << gp_pin << std::endl;
        }
        //! gpio_get(gp_pin);
        return !occupied;
    }

private:
    mcp23017 *expander;

    uint8_t gp_pin;
};

class aztrax_ssr6_gpio : public trainman::module_control::occupancy_detector_array
{
public:
    aztrax_ssr6_gpio(mcp23017 *_expander) : expander(_expander)
    {
    }
    virtual const trainman::module_control::occupancy_detector &get_detector(uint32_t sensor_id) const
    {
        return detectors[sensor_id];
    }
    virtual uint32_t get_num_sensors() const
    {
        return detectors.size();
    }
    void add_detector(uint8_t gp_pin)
    {
        detectors.emplace_back(expander, gp_pin);
    }

private:
    mcp23017 *expander;

    std::vector<aztrax_ir_detector> detectors;
};

class mcp23017_light : public trainman::module_control::light
{
public:
    mcp23017_light(mcp23017 *_expander, uint8_t _port) : expander(_expander), port(_port)
    {

        expander->write_pin(port, false);
    }
    virtual const std::string &get_description() const
    {
        static const std::string res = "mcp23017";
        return res;
    }
    virtual void set(bool setting)
    {
        expander->write_pin(port, setting);
    }

private:
    mcp23017 *expander;
    uint8_t port;
};

// generic abstraction for set of lights on the module
class mcp23017_light_array : public trainman::module_control::light_array
{
public:
    mcp23017_light_array(mcp23017 *_expander) : expander(_expander) {}
    virtual trainman::module_control::light &get_light(uint32_t light_id)
    {
        return lights[light_id];
    }
    virtual uint32_t get_num_lights() const
    {
        return lights.size();
    }
    void add_light(uint8_t _port)
    {
        lights.emplace_back(expander, _port);
    }

private:
    std::vector<mcp23017_light> lights;
    mcp23017 *expander;
};

// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main()
{
    stdio_init_all();

    sleep_ms(100);
    trainman::log_info << "Trainman Boot..." << std::endl;
    trainman::version::print_header("Embedded MCU Firmware");

    trainman::log_debug << "1s wait to stabilize peripheral voltage" << std::endl;

    sleep_ms(1000);
    trainman::log_info << "Setting up I2C1 (for SSD1306)" << std::endl;
    // Initialize I2C1 at 400 kHz.
    i2c_init(i2c1, 400'000);

    gpio_set_function(SDA_PIN_I2C1, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN_I2C1, GPIO_FUNC_I2C);

    // Weak internal pull-ups.
    // External/onboard pull-ups still recommended.
    gpio_pull_up(SDA_PIN_I2C1);
    gpio_pull_up(SCL_PIN_I2C1);

    trainman::log_info << "Setting up I2C0 (for MCP32017)" << std::endl;

    // Initialize I2C0 at 100 kHz.
    i2c_init(i2c0, 100'000);

    gpio_set_function(SDA_PIN_I2C0, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN_I2C0, GPIO_FUNC_I2C);

    gpio_pull_up(SDA_PIN_I2C0);
    gpio_pull_up(SCL_PIN_I2C0);

    trainman::log_info << "Allocating ethernet driver" << std::endl;
    std::shared_ptr<trainman::server> ethernet(new trainman::w5500_ethernet_server);

    trainman::log_info << "Allocating display driver" << std::endl;

    std::shared_ptr<trainman::display> display(new ssd1306(i2c1, 0x3C));

    trainman::log_info << "Initializing ethernet driver" << std::endl;

    bool ethernet_status = ethernet->initialize();
    if (ethernet_status)
    {
        trainman::log_info << "Ethernet OK" << std::endl;
    }
    else
    {
        trainman::log_error << "Ethernet initialization failed" << std::endl;
    }
    trainman::log_info << "Initializing display driver" << std::endl;

    bool display_status = display->init();
    if (display_status)
    {
        trainman::log_info << "Display OK" << std::endl;

        display->clear();

        display->text(0, 0, "TRAINMAN Starting");

        if (!display->show())
        {
            trainman::log_error << "SSD1306 update failed" << std::endl;
        }
    }
    else
    {
        trainman::log_error << "SSD1306 initialization failed" << std::endl;
    }

    if (!ethernet_status || !display_status)
    {
        while (true)
        {

            sleep_ms(1000);
        }
    }

    trainman::log_info << "Allocating MCP 23017" << std::endl;

    mcp23017 outputs(i2c0, 0x27); // can have multiple chips under the same controller
    int i = 0;

    bool outputs_ok = outputs.init(0b0111'1111'0000'0001,
                                   0b0111'1111'0000'0001,
                                   0b1000'0000'1111'1110);

    // Reset the MCU if the main loop stalls for 2 s.
    trainman::log_info
        << "Allocating watchdog timer driver" << std::endl;
    std::shared_ptr<trainman::module_control::watchdog_timer> watchdog(new watchdog_timer_pico(1000));
    trainman::log_info << "Timer driver ready" << std::endl;

    watchdog->update();

    trainman::log_info << "Allocating time abstraction" << std::endl;
    std::shared_ptr<trainman::module_control::time_abstraction> time_abs(new time_abstraction_pico);
    trainman::log_info << "Time abstraction ready" << std::endl;

    trainman::log_info << "Allocating Light Array Abstraction abstraction" << std::endl;
    auto _light_array = new mcp23017_light_array(&outputs);
    /// TEMPORARY HARD LINKAGE; MAKE THIS CONFIGURABLE
    _light_array->add_light(1);
    _light_array->add_light(2);
    _light_array->add_light(3);
    _light_array->add_light(4);
    _light_array->add_light(5);
    _light_array->add_light(6);

    std::shared_ptr<trainman::module_control::light_array> light_array(_light_array);

    trainman::log_info << "Light Array Abstraction abstraction ready" << std::endl;

    trainman::log_info << "Allocating occupancy detector array" << std::endl;
    auto _det_array = new aztrax_ssr6_gpio(&outputs);
    /// TEMPORARY HARD LINKAGE; MAKE THIS CONFIGURABLE
    _det_array->add_detector(8);
    _det_array->add_detector(9);
    _det_array->add_detector(10);
    _det_array->add_detector(11);
    _det_array->add_detector(12);
    _det_array->add_detector(13);
    _det_array->add_detector(14);
    _det_array->add_detector(0);

    std::shared_ptr<trainman::module_control::occupancy_detector_array> ir_detector_array(_det_array);
    trainman::log_info << "Occupancy detector array driver ready" << std::endl;
    trainman::log_info << "ALL SYSTEMS GO" << std::endl;

    trainman::log_info << "Initializing module control" << std::endl;
    trainman::module_control::module_control module(ethernet, display, watchdog, time_abs, ir_detector_array, light_array);

    module.module_control_main_loop();
}
