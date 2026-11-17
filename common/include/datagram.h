#pragma once
#include "networking_primitives.h"
#include "message.h"
#include <array>
#include <algorithm>

namespace trainman
{
    static constexpr unsigned default_datagram_size = 256;
    static constexpr unsigned datagram_magic_number = 0x14351435;

    // structure always big endian on the wire
    struct datagram_payload_struct
    {
        public:
        datagram_payload_struct() {}
        uint32_t magic;          // 0-3
        uint32_t checksum;       // 4-7: checksum of everything except the magic and checksum itself;
        uint64_t version;        // 8-15 version
        uint32_t message_code;   // 16-19: message; 0=undefined, 1=hello
        uint64_t seq_num;        // 20-27: sequential number
        uint32_t reserved_28_31; // reserved
        uint32_t reserved_32_35; // reserved
        uint32_t reserved_36_39; // reserved
        uint32_t reserved_40_43; // reserved
        uint32_t reserved_44_47; // reserved
        uint32_t reserved_48_51; // reserved
        uint32_t reserved_52_55; // reserved
        uint32_t reserved_56_59; // reserved
        uint8_t reserved_60;     // reserved
        uint8_t reserved_61;     // reserved
        uint8_t reserved_62;     // reserved
        uint8_t format;          // host format or wire format - should be always 1
        message_union message;   // 192 bytes for actual message

        // mark message type, magic and calculate checksum
        void prepare(uint32_t _message_code);
        bool validate() const;

    private:
        uint32_t compute_checksum() const;
    } __attribute__((packed)); // total 256 bytes

    class datagram
    {
    public:
        datagram(ip_address _sender_ip, udp_port _sender_udp_port,
                 ip_address _recipient_ip, udp_port _recipient_udp_port)
            : sender_ip(_sender_ip), sender_udp_port(_sender_udp_port),
              recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port) {}

        datagram(ip_address _recipient_ip, udp_port _recipient_udp_port)
            : recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port) {}

        datagram(ip_address _recipient_ip, udp_port _recipient_udp_port,
                 trainman::datagram_payload_struct *_payload)
            : recipient_ip(_recipient_ip), recipient_udp_port(_recipient_udp_port)
        {
            std::copy_n((uint8_t *)_payload, internal_buffer.size(), internal_buffer.begin());
        }

        uint8_t &operator[](std::size_t index)
        {
            return internal_buffer[index];
        }

        const uint8_t *raw_data() const { return internal_buffer.data(); }
        uint8_t *raw_data() { return internal_buffer.data(); }
        const datagram_payload_struct *payload() { return (const trainman::datagram_payload_struct *)internal_buffer.data(); }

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
        ip_address sender_ip{};
        udp_port sender_udp_port;
        ip_address recipient_ip{};
        udp_port recipient_udp_port;
        std::array<uint8_t, default_datagram_size> internal_buffer{};
    };
}