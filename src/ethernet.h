#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>

#include "pico/time.h"

extern "C"
{
#include "wizchip_conf.h"
}
namespace trainman
{
    static constexpr unsigned datagram_size = 256;
    using ip_address = std::array<uint8_t, 4>;
    using udp_port = uint16_t;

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

    class server
    {
    public:
        virtual bool initialize() = 0;
        virtual std::optional<datagram> poll() = 0;
        virtual bool write(const datagram &_datagram) = 0;
        virtual bool ready() const = 0;
    };

    class w5500_ethernet_server : public server
    {
    public:
        w5500_ethernet_server() = default;

        w5500_ethernet_server(const w5500_ethernet_server &) = delete;
        w5500_ethernet_server &operator=(const w5500_ethernet_server &) = delete;

        bool initialize();

        std::optional<datagram> poll();

        bool write(const datagram &_datagram);

        bool ready() const;

    private:
        // --------------------------------------------------
        // Hardware configuration
        // --------------------------------------------------

        static constexpr unsigned PinMiso = 16;
        static constexpr unsigned PinCs = 17;
        static constexpr unsigned PinSck = 18;
        static constexpr unsigned PinMosi = 19;
        static constexpr unsigned PinRst = 20;

        static constexpr uint32_t SpiBaudrate = 4'000'000;

        // --------------------------------------------------
        // Network configuration
        // --------------------------------------------------

        static constexpr uint8_t UdpSocket = 0;
        static constexpr uint8_t DhcpSocket = 1;

        static constexpr uint16_t UdpPort = 50000;

        static constexpr std::size_t BufferSize = 2048;

        // --------------------------------------------------
        // Object state
        // --------------------------------------------------

        wiz_NetInfo netInfo_{};

        alignas(4)
            std::array<uint8_t, BufferSize> dhcpBuffer_{};

        std::array<uint8_t, BufferSize> udpBuffer_{};

        repeating_timer_t dhcpTimer_{};

        bool dhcpReady_ = false;
        bool udpOpened_ = false;
        bool reopenUdp_ = false;

        // Single-instance callback bridge for WIZnet.
        inline static w5500_ethernet_server *instance_ = nullptr;

        // --------------------------------------------------
        // SPI callbacks
        // --------------------------------------------------

        static void select();

        static void deselect();

        static uint8_t readByte();

        static void writeByte(uint8_t value);

        static void readBurst(
            uint8_t *buffer,
            uint16_t length);

        static void writeBurst(
            uint8_t *buffer,
            uint16_t length);

        // --------------------------------------------------
        // Hardware initialization
        // --------------------------------------------------

        void generateMacAddress();

        bool initializeHardware();

        static void waitForLink();

        // --------------------------------------------------
        // DHCP
        // --------------------------------------------------

        void startDhcp();

        static bool dhcpTimerCallback(
            repeating_timer_t *timer);

        static void dhcpAssignedCallback();

        static void dhcpConflictCallback();

        void applyDhcpConfiguration();

        void handleDhcpConflict();

        // --------------------------------------------------
        // UDP socket
        // --------------------------------------------------

        bool openUdpSocket();

        void closeUdpSocket();

        std::optional<datagram> pollUdp();

        // --------------------------------------------------
        // Utilities
        // --------------------------------------------------

        static void printIp(
            const char *label,
            const uint8_t *ip);
    };
}
