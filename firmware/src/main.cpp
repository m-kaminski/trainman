#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>
#include "version.h"
#include "module.h"
#include "logger.h"

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "w5500_ethernet_server.h"
#include "train_semaphore.h"
#include "module_control.h"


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
// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main()
{
    stdio_init_all();

    sleep_ms(3000);
    trainman::version::print_header("Embedded MCU Firmware");

    std::shared_ptr<trainman::server> ethernet(new trainman::w5500_ethernet_server);
    // Reset the MCU if the main loop stalls for 2 s.

    std::shared_ptr<trainman::module_control::watchdog_timer> watchdog(new watchdog_timer_pico(2000));
    std::shared_ptr<trainman::module_control::time_abstraction> time_abs(new time_abstraction_pico);
    trainman::module_control::module_control module(ethernet, watchdog, time_abs);
    if (!ethernet->initialize())
    {
        trainman::log_error << "Ethernet initialization failed" << std::endl;

        while (true)
        {
            sleep_ms(1000);
        }
    }
    module.module_control_main_loop();
}
