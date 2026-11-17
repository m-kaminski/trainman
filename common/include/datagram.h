#pragma once
#include "networking_primitives.h"
namespace trainman {
    static constexpr unsigned datagram_size = 256;
    class datagram
    {
    public:
        datagram(ip_address _sender_ip, udp_port _sender_udp_port,
                 ip_address _recipient_ip, udp_port _recipient_udp_port) : sender_ip(_sender_ip), sender_udp_port(_sender_udp_port),
                                                                                       recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port) {}
        uint8_t &operator[](std::size_t index)
        {
            return internal_buffer[index];
        }
        constexpr const uint8_t *data() const { return internal_buffer.data(); }
        void swap_ip()
        {
            std::swap(sender_ip, recipient_ip);
            std::swap(sender_udp_port, recipient_udp_port);
        }
        constexpr const ip_address get_recipent_ip() const { return recipient_ip; }
        constexpr const ip_address get_sender_ip() const { return sender_ip; }
        udp_port get_sender_udp_port() const { return sender_udp_port; }
        udp_port get_recipient_udp_port() const { return recipient_udp_port; }

    protected:
        std::array<uint8_t, datagram_size> internal_buffer{};
        ip_address sender_ip{};
        udp_port sender_udp_port;
        ip_address recipient_ip{};
        udp_port recipient_udp_port;
    };
}