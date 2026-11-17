#include <iostream>
#include "train_semaphore.h"
#include "udp_socket_client.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>
#include "version.h"

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
// --------------------------------------------------
// Application entry point
// --------------------------------------------------


int main(int argc, char **argv)
{
    if (argc < 4)
    {
        std::cout << "Usage: " << argv[0] << " <IP_ADDR> <color> <on/off>" << std::endl;
        return 1;
    }

    trainman::version::print_header("CLI Command Client");


    trainman::ip_address ip_addr(argv[1]);
    trainman::udp_port udp_port(50000);
    trainman::datagram_payload_struct msg;

    trainman::train_semaphore_light_color color_setting = trainman::train_semaphore_light_color::undefined;
    trainman::train_semaphore_light_state state_setting;

    // parse color
    std::string color_str(argv[2]);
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
        std::cout << "Incorrect color setting: " << color_str << std::endl;
        return 1;
    }

    // parse state
    std::string state_str(argv[3]);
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
        std::cout << "Incorrect state setting: " << state_setting << std::endl;
        return 1;
    }

    // generate message
    msg.message_code = (uint32_t)trainman::message_enum::set_train_semaphore;
    new (&msg.message.set_train_semaphore) trainman::message_set_train_semaphore(100,
                                                                                 color_setting,
                                                                                 state_setting);

    // generate datagram
    trainman::datagram d(ip_addr, udp_port, &msg);

    // start client
    trainman::udp_socket_client c;
    c.initialize();
    c.write(d);
    
    return 0;
}
