#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>
#include "version.h"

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
    trainman::version::print_header("Embedded MCU Firmware");

    std::shared_ptr<trainman::server> ethernet(new trainman::w5500_ethernet_server);
    // Reset the MCU if the main loop stalls for 2 s.
    watchdog_enable(2000, true);
    std::uint32_t iteration = 0;

    if (!ethernet->initialize())
    {
        std::cout << "Ethernet initialization failed" << std::endl;

        while (true)
        {
            sleep_ms(1000);
        }
    }

    trainman::train_semaphore s1;
    std::optional<std::pair<trainman::ip_address, trainman::udp_port>> monitor;

    while (true)
    {
        watchdog_update();

        auto opt = ethernet->poll();

        if (opt)
        {
            auto request = opt.value();
            const trainman::datagram_payload_struct *msg = request.payload();

            std::cout << "Command: " << msg->message_code << " Validation output: " << msg->validate() << std::endl;
            if (msg->message_code == (uint32_t)trainman::message_enum::set_train_semaphore)
            {
                std::cout << "Setting Semaphore: " << msg->message.set_train_semaphore.get_semaphore_id()
                          << " Color: " << msg->message.set_train_semaphore.get_light_color()
                          << " Value: " << msg->message.set_train_semaphore.get_light_state() << std::endl;

                s1.set_aspect(msg->message.set_train_semaphore.get_light_color(),
                              msg->message.set_train_semaphore.get_light_state().get_state());
            }
            if (msg->message_code == (uint32_t)trainman::message_enum::monitor)
            {
                std::cout << "Initiate monitoring for client" << std::endl;
                monitor = std::make_pair(request.get_sender_ip(), request.get_sender_udp_port());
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

            if (monitor)
            {
                auto ip_udp = monitor.value();
                trainman::datagram_payload_struct msg;

                // generate message
                msg.message_code = (uint32_t)trainman::message_enum::heartbeat;
                new (&msg.message.heartbeat) trainman::message_heartbeat;
                msg.message.heartbeat.heartbeat_ctr = iteration;
                // generate datagram
                trainman::datagram d(ip_udp.first, ip_udp.second, &msg);
                ethernet->write(d);
            }
        }

        ++iteration;
        sleep_ms(1);
    }
}
