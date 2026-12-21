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

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "w5500_ethernet_server.h"
#include "train_semaphore.h"
#include "module_control.h"
#include "hardware/uart.h"

constexpr uint SDA_PIN = 2;
constexpr uint SCL_PIN = 3;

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
    aztrax_ir_detector(uint8_t &_gp_pin) : gp_pin(_gp_pin)
    {

        gpio_init(gp_pin);
        gpio_set_dir(gp_pin, GPIO_IN);

        // Internal pull-up to 3.3 V.
        // Open SSR contact = HIGH.
        // Closed SSR contact = LOW.
        gpio_pull_up(gp_pin);
    }
    virtual bool probe() const
    {
        bool occupied = !gpio_get(gp_pin);
        return gp_pin;
    }

private:
    uint8_t gp_pin;
};

class aztrax_ssr6_gpio : public trainman::module_control::occupancy_detector_array
{
public:
    aztrax_ssr6_gpio()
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
        detectors.emplace_back(gp_pin);
    }

private:
    std::vector<aztrax_ir_detector> detectors;
};

// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main()
{
    stdio_init_all();

    sleep_ms(100);
    trainman::log_info << "Trainman Boot..." << std::endl;
    trainman::log_debug << "2s wait to stabilize peripheral voltage" << std::endl;

    sleep_ms(2000);

    // Initialize I2C1 at 100 kHz.
    i2c_init(i2c1, 400'000);

    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);

    // Weak internal pull-ups.
    // External/onboard pull-ups still recommended.
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);

    trainman::version::print_header("Embedded MCU Firmware");
    trainman::log_info << "Allocating ethernet driver" << std::endl;
    std::shared_ptr<trainman::server> ethernet(new trainman::w5500_ethernet_server);

    // Reset the MCU if the main loop stalls for 2 s.

    trainman::log_info << "Allocating display driver" << std::endl;

    std::shared_ptr<trainman::display> display(new ssd1306(i2c1, 0x3C));

    trainman::log_info << "Initializing ethernet driver" << std::endl;

    if (!ethernet->initialize())
    {
        trainman::log_error << "Ethernet initialization failed" << std::endl;
        while (true)
        {

            sleep_ms(1000);
        }
    }
    //    watchdog->update();
    trainman::log_info << "Initializing display driver" << std::endl;

    if (!display->init())
    {
        trainman::log_error << "SSD1306 initialization failed" << std::endl;
        while (true)
        {

            sleep_ms(1000);
        }
    }
    trainman::log_info << "Allocating watchdog timer driver" << std::endl;
    std::shared_ptr<trainman::module_control::watchdog_timer> watchdog(new watchdog_timer_pico(20000));
    trainman::log_info << "Timer driver ready" << std::endl;

    watchdog->update();

    trainman::log_info << "Allocating time abstraction" << std::endl;
    std::shared_ptr<trainman::module_control::time_abstraction> time_abs(new time_abstraction_pico);
    trainman::log_info << "Time abstraction ready" << std::endl;

    trainman::log_info << "Allocating occupancy detector array" << std::endl;
    auto _det_array = new aztrax_ssr6_gpio;
    _det_array->add_detector(6);
    _det_array->add_detector(7);

    std::shared_ptr<trainman::module_control::occupancy_detector_array> ir_detector_array(_det_array);
    trainman::log_info << "Occupancy detector array driver ready" << std::endl;

    trainman::log_info << "Initializing module control" << std::endl;
    trainman::module_control::module_control module(ethernet, display, watchdog, time_abs, ir_detector_array);

    module.module_control_main_loop();
}
