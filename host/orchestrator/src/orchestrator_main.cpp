#include <iostream>
#include "udp_socket_client.h"
#include <cstdint>
#include <sstream>
#include "version.h"
#include "logger.h"
// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        trainman::log_regular << "Usage: " << argv[0] << " <IP_ADDR>" << std::endl;
        return 1;
    }

    trainman::version::print_header("Orchestration Software");

    trainman::ip_address ip_addr(argv[1]);
    trainman::udp_port udp_port(50000);
    trainman::datagram_payload_struct msg;

    // generate message
    msg.message_code = (uint32_t)trainman::message_enum::monitor;
    new (&msg.message.set_train_semaphore) trainman::message_monitor;

    // generate datagram
    trainman::datagram d(ip_addr, udp_port, &msg);

    // start client
    trainman::udp_socket_client client;
    client.initialize();
    client.write(d);

    while (true)
    {
        auto opt = client.poll();

        if (opt)
        {
            auto request = opt.value();
            const trainman::datagram_payload_struct *msg = request.payload();

            if (msg->message_code == (uint32_t)trainman::message_enum::module_parts)
            {
                trainman::log_info << "Received Module Parts: " << msg->message.module_parts.get_semaphore_count() << std::endl;
            }
            if (msg->message_code == (uint32_t)trainman::message_enum::heartbeat)
            {
                trainman::log_debug << "Received HBT: " << msg->message.heartbeat.heartbeat_ctr << std::endl;
            }
            if (msg->message_code == (uint32_t)trainman::message_enum::train_semaphore_status)
            {
                trainman::log_info << "Received Semaphore Status: " << msg->message.train_semaphore_status.get_semaphore() << std::endl;
            }
        }
    }

    return 0;
}
