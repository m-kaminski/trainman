#pragma once
#include <memory>
#include <cstdint>
#include "server.h"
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

        class module_control
        {
        public:
            module_control(std::shared_ptr<trainman::server> _server, std::shared_ptr<watchdog_timer> _watchdog)
                : server(_server), watchdog(_watchdog) {}

            void module_control_main_loop();

        private:
            std::shared_ptr<trainman::server> server;
            std::shared_ptr<watchdog_timer> watchdog;

            void send_semaphore_data(trainman::server &server, trainman::module &module_self, std::pair<trainman::ip_address, trainman::udp_port> ip_udp);
        };
    }
}