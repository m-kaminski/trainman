#pragma once
#include "networking_primitives.h"
#include "message.h"
namespace trainman
{

    // structure always big endian on the wire
    struct datagram_payload_struct
    {
        uint32_t magic;           // 0
        uint32_t checksum;        // 4: checksum of everything except the magic and checksum itself;
        uint32_t message_code;    // 8: message; 0=undefined, 1=hello
        uint32_t reserved_12_15;  // reserved
        uint64_t sequence_number; // 16-23: sequential number
        uint32_t reserved_24_27;  // reserved
        uint32_t reserved_28_31;  // reserved
        uint32_t reserved_32_35;  // reserved
        uint32_t reserved_36_39;  // reserved
        uint32_t reserved_40_43;  // reserved
        uint32_t reserved_44_47;  // reserved
        uint32_t reserved_48_51;  // reserved
        uint32_t reserved_52_55;  // reserved
        uint32_t reserved_56_59;  // reserved
        uint8_t reserved_60;      // reserved
        uint8_t reserved_61;      // reserved
        uint8_t reserved_62;      // reserved
        uint8_t format;           // host format or wire format
        message_union message;    // 192 bytes for actual message
    } __attribute__((packed));    // total 256 bytes

/*
    // convert datagram to wire format ; no-op if already in wire format
    void convert_datagram_to_wire(datagram_payload_struct & d);

    // convert datagram to host format ; no-op if already in host format
    void convert_datagram_to_host(datagram_payload_struct & d);

    // validate datagram (magic, checksum, valid message code)
    bool validate_datagram(datagram_payload_struct & d);
*/

    class datagram
    {
    public:
        datagram(ip_address _sender_ip, udp_port _sender_udp_port,
                 ip_address _recipient_ip, udp_port _recipient_udp_port) : sender_ip(_sender_ip), sender_udp_port(_sender_udp_port),
                                                                           recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port) {}
         datagram(ip_address _recipient_ip, udp_port _recipient_udp_port) :recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port) {}
        uint8_t &operator[](std::size_t index)
        {
            return internal_buffer[index];
        }
         const uint8_t *data() const { return internal_buffer.data(); }
        void swap_ip()
        {
            std::swap(sender_ip, recipient_ip);
            std::swap(sender_udp_port, recipient_udp_port);
        }

         const ip_address get_recipent_ip() const { return recipient_ip; }
         const ip_address get_sender_ip() const { return sender_ip; }
        udp_port get_sender_udp_port() const { return sender_udp_port; }
        udp_port get_recipient_udp_port() const { return recipient_udp_port; }
        unsigned get_size() const { return default_datagram_size; }

    protected:
        static constexpr unsigned default_datagram_size = 256;

        std::array<uint8_t, default_datagram_size> internal_buffer{};
        ip_address sender_ip{};
        udp_port sender_udp_port;
        ip_address recipient_ip{};
        udp_port recipient_udp_port;
    };
}