#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "w5500_ethernet_server.h"
#include "train_semaphore.h"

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

    trainman::train_semaphore s1;
    while (true)
    {
        watchdog_update();

        auto opt = ethernet->poll();

        if (opt)
        {
            auto request = opt.value();
            const trainman::datagram_payload_struct *msg = request.payload();
            
            std::printf("Command: %c, Valid: %d\n", msg->message_code, msg->validate());
            if (msg->message_code == (uint32_t)trainman::message_enum::set_train_semaphore) {
                std::cout << "Setting train_semaphore" << (int)msg->message.set_train_semaphore.train_semaphore_id
                << " Color: " << (int)msg->message.set_train_semaphore.color_id << "/" << (trainman::train_semaphore_light_color)(msg->message.set_train_semaphore.color_id)
                << " Value: " << (int)msg->message.set_train_semaphore.state_id << std::endl;
            
                s1.set_aspect((trainman::train_semaphore_light_color)(msg->message.set_train_semaphore.color_id), msg->message.set_train_semaphore.state_id);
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
                      << "train_semaphore: " << s1
                      << std::endl;
        }

        ++iteration;
        sleep_ms(1);
    }
}
