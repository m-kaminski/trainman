#pragma once
#include <memory>
#include <cstdint>
#include "server.h"
#include "display.h"
#include "module.h"

namespace trainman
{
    namespace module_control
    {

        class watchdog_timer
        {
        public:
            watchdog_timer(uint32_t timeout_ms) {}
            virtual void update() = 0;
        };

        class time_abstraction
        {
        public:
            virtual uint32_t wait_ms(uint32_t timespan_ms) = 0;
        };

        class module_control
        {
        public:
            module_control(std::shared_ptr<trainman::server> _server, std::shared_ptr<trainman::display> _display, std::shared_ptr<watchdog_timer> _watchdog, std::shared_ptr<time_abstraction> _time)
                : server(_server), display(_display), watchdog(_watchdog), time_abs(_time) {}

            void module_control_main_loop();

        private:
            std::shared_ptr<trainman::server> server;
            std::shared_ptr<trainman::display> display;
            std::shared_ptr<watchdog_timer> watchdog;
            std::shared_ptr<time_abstraction> time_abs;
            ::trainman::module module_self;

            void send_semaphore_data(std::pair<trainman::ip_address, trainman::udp_port> ip_udp);
            void update_display();
        };
    }
}