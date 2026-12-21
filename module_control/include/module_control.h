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

        class occupancy_detector
        {
        public:
            virtual bool probe() const = 0;
        };

        class occupancy_detector_array
        {
        public:
            virtual const occupancy_detector & get_detector(uint32_t sensor_id) const = 0;
            virtual uint32_t get_num_sensors() const = 0;
        };

        class light
        {
        public:
            virtual const std::string & get_description() const = 0;
            virtual void set(bool setting) = 0;
        };

        // generic abstraction for set of lights on the module
        class light_array
        {
        public:
            virtual light & get_light(uint32_t light_id) = 0;
            virtual uint32_t get_num_lights() const = 0;
        };

        class module_control
        {
        public:
            module_control(std::shared_ptr<trainman::server> _server, std::shared_ptr<trainman::display> _display, 
                        std::shared_ptr<watchdog_timer> _watchdog, std::shared_ptr<time_abstraction> _time,
                        std::shared_ptr<trainman::module_control::occupancy_detector_array> _occupancy_detector_array,
                        std::shared_ptr<trainman::module_control::light_array> _light_array
                        )
                : server(_server), display(_display), watchdog(_watchdog), time_abs(_time), 
                occupancy_detector_array(_occupancy_detector_array), light_array(_light_array)
                {}

            void module_control_main_loop();

        private:
            std::shared_ptr<trainman::server> server;
            std::shared_ptr<trainman::display> display;
            std::shared_ptr<watchdog_timer> watchdog;
            std::shared_ptr<time_abstraction> time_abs;
            std::shared_ptr<trainman::module_control::occupancy_detector_array> occupancy_detector_array;
            std::shared_ptr<trainman::module_control::light_array> light_array;
            ::trainman::module module_self;

            void send_semaphore_data(std::pair<trainman::ip_address, trainman::udp_port> ip_udp);
            void update_display(std::uint32_t iteration);
        };
    }
}