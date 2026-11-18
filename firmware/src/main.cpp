#include <array>
#include <cstdint>
#include <iostream>
#include <cstdio>
#include <memory>
#include "version.h"
#include "module.h"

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

class watchdog_timer
{
public:
    watchdog_timer(uint32_t timeout_ms) {}
    virtual void update() = 0;
};

class watchdog_timer_pico : public watchdog_timer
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

void send_semaphore_data(trainman::server &server, trainman::module &module_self, std::pair<trainman::ip_address, trainman::udp_port> ip_udp)
{
    trainman::datagram_payload_struct msg;
    {
        msg.message_code = (uint32_t)trainman::message_enum::module_parts;
        new (&msg.message.module_parts) trainman::message_module_parts(module_self.get_semaphore_count(), 0, 0, 0);
        // generate datagram
        trainman::datagram d(ip_udp.first, ip_udp.second, &msg);
        server.write(d);
    }

    for (size_t i = 0; i < module_self.get_semaphore_count(); ++i)
    {

        auto &semaphore = module_self.get_semaphores()[i];

        // generate message
        msg.message_code = (uint32_t)trainman::message_enum::train_semaphore_status;
        new (&msg.message.train_semaphore_status) trainman::message_train_semaphore_status(semaphore);

        // generate datagram
        trainman::datagram d(ip_udp.first, ip_udp.second, &msg);
        server.write(d);
    }
}

void module_control_main_loop(std::shared_ptr<trainman::server> server, watchdog_timer &watchdog)
{

    trainman::module module_self;
    std::optional<std::pair<trainman::ip_address, trainman::udp_port>> monitor;
    std::uint32_t iteration = 0;

    while (true)
    {
        watchdog.update();

        auto opt = server->poll();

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

                auto semaphore_opt = module_self.get_semaphore_by_id(msg->message.set_train_semaphore.get_semaphore_id());
                if (semaphore_opt)
                {
                    auto s1 = semaphore_opt.value();
                    if (s1)
                    {
                        s1->set_aspect(msg->message.set_train_semaphore.get_light_color(),
                                       msg->message.set_train_semaphore.get_light_state().get_state());
                    }
                    else
                    {
                        std::cout << "Semaphore pointer is null" << std::endl;
                    }
                }
                else
                {
                    std::cout << "Semaphore not found" << std::endl;
                }
                // respond with state of all the semaphors
                send_semaphore_data(*server, module_self, std::make_pair(request.get_sender_ip(), request.get_sender_udp_port()));
            }
            else if (msg->message_code == (uint32_t)trainman::message_enum::add_train_semaphore)
            {
                std::cout << "Adding Semaphore: " << msg->message.add_train_semaphore.get_semaphore_id() << std::endl;
                if (auto semaphore_opt = module_self.get_semaphore_by_id(msg->message.add_train_semaphore.get_semaphore_id()); semaphore_opt)
                {
                    std::cout << "Semaphore already exists" << std::endl;
                }
                else
                {
                    module_self.add_semaphore(
                        trainman::train_semaphore(
                            msg->message.add_train_semaphore.get_semaphore_id(),
                            msg->message.add_train_semaphore.get_i2c_address(),
                            msg->message.add_train_semaphore.get_i2c_bus(),
                            msg->message.add_train_semaphore.get_port()));
                    std::cout << "Semaphore added" << std::endl;
                }
                // respond with state of all the semaphors
                send_semaphore_data(*server, module_self, std::make_pair(request.get_sender_ip(), request.get_sender_udp_port()));
            }
            else if (msg->message_code == (uint32_t)trainman::message_enum::monitor)
            {
                std::cout << "Initiate monitoring for client" << std::endl;
                monitor = std::make_pair(request.get_sender_ip(), request.get_sender_udp_port());
            }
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
                      << std::endl;

            for (auto &semaphore : module_self.get_semaphores())
            {
                std::cout << semaphore << std::endl;
            }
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
                server->write(d);

                send_semaphore_data(*server, module_self, ip_udp);
            }
        }

        ++iteration;
        sleep_ms(1);
    }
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

    watchdog_timer_pico watchdog(2000);
    if (!ethernet->initialize())
    {
        std::cout << "Ethernet initialization failed" << std::endl;

        while (true)
        {
            sleep_ms(1000);
        }
    }
    module_control_main_loop(ethernet, watchdog);
}
