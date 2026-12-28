#include "module_control.h"
#include "module.h"
#include <iostream>
#include <optional>
#include <sstream>
#include "logger.h"

const uint32_t heartbeat_print_interval = 20;
void trainman::module_control::module_control::module_control_main_loop()
{

    std::optional<std::pair<trainman::ip_address, trainman::udp_port>> monitor;
    std::uint32_t iteration = 0;

    while (true)
    {
        watchdog->update();

        auto opt = server->poll();

        if (opt)
        {
            auto request = opt.value();
            const trainman::datagram_payload_struct *msg = request.payload();

            trainman::log_info << "Command: " << msg->message_code << " Validation output: " << msg->validate() << std::endl;
            if (msg->message_code == (uint32_t)trainman::message_enum::set_train_semaphore)
            {
                trainman::log_info << "Setting Semaphore: " << msg->message.set_train_semaphore.get_semaphore_id()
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

                                       ///TEMPORARY HARD LINKAGE; MAKE THIS CONFIGURABLE
                        if (s1->get_semaphore_id() %2)
                        light_array->get_light((int)msg->message.set_train_semaphore.get_light_color()-1)
                            .set(msg->message.set_train_semaphore.get_light_state().get_state());
                        else

                        light_array->get_light((int)msg->message.set_train_semaphore.get_light_color()-1+3)
                            .set(msg->message.set_train_semaphore.get_light_state().get_state());
                        
                    }
                    else
                    {
                        trainman::log_warn << "Semaphore pointer is null" << std::endl;
                    }
                }
                else
                {
                    trainman::log_warn << "Semaphore not found" << std::endl;
                }
                // respond with state of all the semaphors
                send_semaphore_data(std::make_pair(request.get_sender_ip(), request.get_sender_udp_port()));
            }
            else if (msg->message_code == (uint32_t)trainman::message_enum::add_train_semaphore)
            {
                trainman::log_info << "Adding Semaphore: " << msg->message.add_train_semaphore.get_semaphore_id() << std::endl;
                if (auto semaphore_opt = module_self.get_semaphore_by_id(msg->message.add_train_semaphore.get_semaphore_id()); semaphore_opt)
                {
                    trainman::log_info << "Semaphore already exists" << std::endl;
                }
                else
                {
                    module_self.add_semaphore(
                        trainman::train_semaphore(
                            msg->message.add_train_semaphore.get_semaphore_id(),
                            msg->message.add_train_semaphore.get_i2c_address(),
                            msg->message.add_train_semaphore.get_i2c_bus(),
                            msg->message.add_train_semaphore.get_port()));
                    trainman::log_info << "Semaphore added" << std::endl;
                }
                // respond with state of all the semaphors
                send_semaphore_data(std::make_pair(request.get_sender_ip(), request.get_sender_udp_port()));
            }
            else if (msg->message_code == (uint32_t)trainman::message_enum::monitor)
            {
                trainman::log_info << "Initiate monitoring for client" << std::endl;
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

        if (!(iteration % heartbeat_print_interval))
        {
            trainman::log_trace << "Heartbeat: " << iteration / heartbeat_print_interval << ", "
                                << std::endl;

            for (auto &semaphore : module_self.get_semaphores())
            {
                trainman::log_trace << semaphore << std::endl;
            }
            for (int i = 0 ; i != occupancy_detector_array->get_num_sensors() ; ++i) {
                trainman::log_trace << "Track occupancy sensor " << i << " " 
                << (occupancy_detector_array->get_detector(i).probe() ? "occupied" : "clear") << std::endl;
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

                send_semaphore_data(ip_udp);
            }
        }

        update_display(iteration);

        ++iteration;
        time_abs->wait_ms(1);
    }
}
void trainman::module_control::module_control::update_display(std::uint32_t iteration)
{

    display->clear();

    display->text(0, 0, "TRAINMAN V0.1");
    display->hline(0, 8, 128);

    auto ip_udp = server->get_ip_udp();
    if (ip_udp)
    {
        std::stringstream ss;
        ss << ip_udp.value().first.str() << ":" << ip_udp.value().second;
        display->text(0, 22, ss.str());
    }
    else
    {
        display->text(0, 22, "Connecting...");
    }
    std::stringstream ss;
    ss << iteration;
            display->text(0, 30, ss.str().c_str());

            for (int i = 0 ; i != occupancy_detector_array->get_num_sensors() ; ++i) {
                        display->text(i*15, 38, (occupancy_detector_array->get_detector(i).probe() ? "OC" : "CL"));

                 
            }

    if (!display->show())
    {
        trainman::log_error << "SSD1306 update failed"<< std::endl;
    }
}

void trainman::module_control::module_control::send_semaphore_data(std::pair<trainman::ip_address, trainman::udp_port> ip_udp)
{
    trainman::datagram_payload_struct msg;
    {
        msg.message_code = (uint32_t)trainman::message_enum::module_parts;
        new (&msg.message.module_parts) trainman::message_module_parts(module_self.get_semaphore_count(), 0, 0, 0);
        // generate datagram
        trainman::datagram d(ip_udp.first, ip_udp.second, &msg);
        server->write(d);
    }

    for (size_t i = 0; i < module_self.get_semaphore_count(); ++i)
    {

        auto &semaphore = module_self.get_semaphores()[i];

        // generate message
        msg.message_code = (uint32_t)trainman::message_enum::train_semaphore_status;
        new (&msg.message.train_semaphore_status) trainman::message_train_semaphore_status(semaphore);

        // generate datagram
        trainman::datagram d(ip_udp.first, ip_udp.second, &msg);
        server->write(d);
    }
}