#include <iostream>
#include "train_semaphore.h"
#include "udp_socket_client.h"
#include <cstdint>
#include <sstream>
#include "version.h"
#include <chrono>
#include "logger.h"
// --------------------------------------------------
// Application entry point
// --------------------------------------------------

std::optional<trainman::datagram> set_train_semaphore(int argc, char **argv, trainman::ip_address ip_addr, trainman::udp_port udp_port)
{

    if (argc < 6)
    {
        trainman::log_regular << "Usage: " << argv[0] << " <IP_ADDR> set <id> <color> <on/off>" << std::endl;
        return std::nullopt;
    }

    trainman::datagram_payload_struct msg;

    trainman::train_semaphore_light_color color_setting = trainman::train_semaphore_light_color::undefined;
    trainman::train_semaphore_light_state state_setting;
    // parse id
    uint32_t semaphore_id = std::stoul(argv[3]);

    // parse color
    std::string color_str(argv[4]);
    for (int i = 0; i < static_cast<int>(trainman::train_semaphore_light_color::max_value); ++i)
    {
        std::stringstream ss;
        auto tmp_color = static_cast<trainman::train_semaphore_light_color>(i);
        ss << tmp_color;
        if (ss.str() == color_str)
        {
            color_setting = tmp_color;
        }
    }
    if (color_setting == trainman::train_semaphore_light_color::undefined)
    {
        trainman::log_error << "Incorrect color setting: " << color_str << std::endl;
        return std::nullopt;
    }

    // parse state
    std::string state_str(argv[5]);
    if (state_str == "on")
    {
        state_setting.set_state(true);
    }
    else if (state_str == "off")
    {
        state_setting.set_state(false);
    }
    else
    {
        trainman::log_error << "Incorrect state setting: " << state_setting << std::endl;
        return std::nullopt;
    }

    // generate message
    msg.message_code = (uint32_t)trainman::message_enum::set_train_semaphore;
    new (&msg.message.set_train_semaphore) trainman::message_set_train_semaphore(semaphore_id,
                                                                                 color_setting,
                                                                                 state_setting);

    // generate datagram
    trainman::datagram d(ip_addr, udp_port, &msg);
    return d;
}

std::optional<trainman::datagram> add_train_semaphore(int argc, char **argv, trainman::ip_address ip_addr, trainman::udp_port udp_port)
{

    if (argc < 3)
    {
        trainman::log_regular << "Usage: " << argv[0] << " <IP_ADDR> add <id>" << std::endl;
        return std::nullopt;
    }

    trainman::datagram_payload_struct msg;

    // parse id
    uint32_t semaphore_id = std::stoul(argv[3]);

    // generate message
    msg.message_code = (uint32_t)trainman::message_enum::add_train_semaphore;
    new (&msg.message.add_train_semaphore) trainman::message_add_train_semaphore(semaphore_id, 0, 0, 0);

    // generate datagram
    trainman::datagram d(ip_addr, udp_port, &msg);
    return d;
}

int main(int argc, char **argv)
{
    if (argc < 3)
    {
        trainman::log_regular << "Usage: " << argv[0] << " <IP_ADDR> <subcommand>" << std::endl;
        return 1;
    }

    trainman::version::print_header("CLI Command Client");

    trainman::ip_address ip_addr(argv[1]);
    trainman::udp_port udp_port(50000);

    std::string subcommand(argv[2]);

    std::optional<trainman::datagram> d_opt = std::nullopt;

    if (subcommand == "set_semaphore")
    {
        d_opt = set_train_semaphore(argc, argv, ip_addr, udp_port);
    }
    else if (subcommand == "add_semaphore")
    {
        d_opt = add_train_semaphore(argc, argv, ip_addr, udp_port);
    }
    else
    {
        trainman::log_error << "Unknown subcommand: " << subcommand << std::endl;
        return 1;
    }

    if (!d_opt)
    {
        trainman::log_error << "Failed to create datagram" << std::endl;
        return 1;
    }

    // start client
    trainman::udp_socket_client c;
    c.initialize();
    c.write(d_opt.value());

    bool received_response = false;
    auto start = std::chrono::steady_clock::now();
    uint16_t semaphore_count = UINT16_MAX;
    uint16_t semaphore_info_received = 0;
    while (true)
    {
        auto opt = c.poll();
        if (opt)
        {
            auto request = opt.value();
            const trainman::datagram_payload_struct *msg = request.payload();
            if (msg->message_code == (uint32_t)trainman::message_enum::module_parts)
            {
                semaphore_count = msg->message.module_parts.get_semaphore_count();
                trainman::log_info << "Received Module Parts:\n * Semaphore Count: " << semaphore_count << std::endl;
                received_response = true;
            }
            if (msg->message_code == (uint32_t)trainman::message_enum::train_semaphore_status)
            {
                auto semaphore = msg->message.train_semaphore_status.get_semaphore();                
                if (0 == semaphore_info_received) {
                    trainman::log_regular << "Received Semaphore Status:" << std::endl;
                }
                trainman::log_regular << " * " << semaphore << std::endl;
                received_response = true;
                semaphore_info_received++;
            }
        }
        auto end = std::chrono::steady_clock::now();
        auto elapsed = std::chrono::duration_cast<std::chrono::milliseconds>(end - start);
        if (elapsed.count() > 1000 || semaphore_count == semaphore_info_received) // 1 seconds
        {
            break;
        }
    }
    if (!received_response)
    {
        trainman::log_regular << trainman::version::ascii_hline << std::endl;
        trainman::log_regular << "No response received within 1 second. Likely module offline or dead" << std::endl;
    }
    trainman::log_regular << trainman::version::ascii_hline << std::endl;

    return 0;
}
