
#pragma once

#include <array>
#include <cstddef>
#include <cstdint>

#include "pico/time.h"

extern "C" {
#include "wizchip_conf.h"
}

class EthernetTest {
public:
    EthernetTest() = default;

    EthernetTest(const EthernetTest&) = delete;
    EthernetTest& operator=(const EthernetTest&) = delete;

    bool initialize();

    void poll();

    bool ready() const;

private:

    // --------------------------------------------------
    // Hardware configuration
    // --------------------------------------------------

    static constexpr unsigned PinMiso = 16;
    static constexpr unsigned PinCs   = 17;
    static constexpr unsigned PinSck  = 18;
    static constexpr unsigned PinMosi = 19;
    static constexpr unsigned PinRst  = 20;

    static constexpr uint32_t SpiBaudrate = 4'000'000;

    // --------------------------------------------------
    // Network configuration
    // --------------------------------------------------

    static constexpr uint8_t UdpSocket  = 0;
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
    inline static EthernetTest* instance_ = nullptr;

    // --------------------------------------------------
    // SPI callbacks
    // --------------------------------------------------

    static void select();

    static void deselect();

    static uint8_t readByte();

    static void writeByte(uint8_t value);

    static void readBurst(
        uint8_t* buffer,
        uint16_t length
    );

    static void writeBurst(
        uint8_t* buffer,
        uint16_t length
    );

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
        repeating_timer_t* timer
    );

    static void dhcpAssignedCallback();

    static void dhcpConflictCallback();

    void applyDhcpConfiguration();

    void handleDhcpConflict();

    // --------------------------------------------------
    // UDP socket
    // --------------------------------------------------

    bool openUdpSocket();

    void closeUdpSocket();

    void pollUdp();

    // --------------------------------------------------
    // Utilities
    // --------------------------------------------------

    static void printIp(
        const char* label,
        const uint8_t* ip
    );
};
