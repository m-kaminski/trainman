#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "w5500_ethernet.h"
#include "semaphore.h"

extern "C"
{
#include "wizchip_conf.h"
#include "w5500.h"
#include "socket.h"
#include "dhcp.h"
}

// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main()
{
    stdio_init_all();

    sleep_ms(3000);

    std::printf(
        "\nTrainman C++ W5500 DHCP/UDP test\n");

    std::shared_ptr<trainman::server> ethernet(new trainman::w5500_ethernet_server);
    // Reset the MCU if the main loop stalls for 2 s.
    watchdog_enable(2000, true);
    std::uint32_t iteration = 0;

    if (!ethernet->initialize())
    {
        std::printf("Ethernet initialization failed\n");

        while (true)
        {
            sleep_ms(1000);
        }
    }

    trainman::semaphore s1;
    while (true)
    {
        watchdog_update();

        auto opt = ethernet->poll();

        if (opt)
        {
            auto request = opt.value();
            std::printf("Command: %c\n", request[0]);

            switch (request[0])
            {
            case 'r':
                s1.set_aspect(trainman::semaphore_light_color::red, false);
                break;
            case 'R':
                s1.set_aspect(trainman::semaphore_light_color::red, true);
                break;
            case 'y':
                s1.set_aspect(trainman::semaphore_light_color::yellow, false);
                break;
            case 'Y':
                s1.set_aspect(trainman::semaphore_light_color::yellow, true);
                break;
            case 'g':
                s1.set_aspect(trainman::semaphore_light_color::green, false);
                break;
            case 'G':
                s1.set_aspect(trainman::semaphore_light_color::green, true);
                break;
            }

            request.swap_ip();
            ethernet->write(request);
        }

        // Other Trainman subsystems could be
        // serviced here:
        //
        // trainDetector.poll();
        // signals.poll();
        // crossing.poll();
        // display.poll();

        if (!(iteration % 1000))
        {
            std::cout << "Heartbeat: " << iteration / 1000 << ", "
                      << "Semaphore: " << s1
                      << std::endl;
        }

        ++iteration;
        sleep_ms(1);
    }
}
