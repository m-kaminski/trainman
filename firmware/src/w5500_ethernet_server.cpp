#include "w5500_ethernet_server.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "pico/unique_id.h"
#include "hardware/spi.h"
#include <array>
#include <cstdint>
#include <cstdio>

extern "C"
{
#include "wizchip_conf.h"
#include "w5500.h"
#include "socket.h"
#include "dhcp.h"
}
using namespace trainman;

bool w5500_ethernet_server::initialize()
{
    instance_ = this;

    generateMacAddress();

    if (!initializeHardware())
    {
        return false;
    }

    waitForLink();

    startDhcp();

    if (!add_repeating_timer_ms(
            -1000,
            &w5500_ethernet_server::dhcpTimerCallback,
            nullptr,
            &dhcpTimer_))
    {

        std::printf("Failed to create DHCP timer\n");
        return false;
    }

    return true;
}

bool w5500_ethernet_server::ready() const
{
    return dhcpReady_ && udpOpened_;
}

std::optional<datagram> w5500_ethernet_server::poll()
{
    // Advance DHCP negotiation / renewal.
    const auto status = DHCP_run();

    if (status == DHCP_FAILED ||
        status == DHCP_STOPPED)
    {

        std::printf("DHCP failed; restarting\n");

        closeUdpSocket();

        dhcpReady_ = false;
        reopenUdp_ = false;

        DHCP_stop();

        sleep_ms(1000);

        startDhcp();

        return std::nullopt;
    }

    // An address conflict may have invalidated
    // our previous network configuration.
    if (!dhcpReady_)
    {
        closeUdpSocket();
        return std::nullopt;
    }

    // Open the application socket when DHCP
    // completes or the address changes.
    if (reopenUdp_ || !udpOpened_)
    {

        closeUdpSocket();

        udpOpened_ = openUdpSocket();

        reopenUdp_ = !udpOpened_;
    }

    if (udpOpened_)
    {
        return pollUdp();
    }
    return std::nullopt;
}

bool w5500_ethernet_server::write(const datagram &_datagram)
{

    // Echo the received payload back to sender.
    const auto sent = ::sendto(
        UdpSocket,
        const_cast<uint8_t *>(_datagram.raw_data()),
        _datagram.get_size(),
        const_cast<uint8_t *>(_datagram.get_recipent_ip().data()),
        _datagram.get_recipient_udp_port());

    if (sent < 0)
    {
        std::printf(
            "sendto() failed: %ld\n",
            static_cast<long>(sent));

        return false;
    }
    else
    {
        std::printf(
            "TX: %ld bytes to\n",
            static_cast<long>(sent));
                        printIp("IP address", const_cast<uint8_t *>(_datagram.get_recipent_ip().data()));


        std::printf(
            "Port: %d \n",
            _datagram.get_recipient_udp_port());
        return true;
    }
}

void w5500_ethernet_server::select()
{
    gpio_put(PinCs, 0);
}

void w5500_ethernet_server::deselect()
{
    gpio_put(PinCs, 1);
}

uint8_t w5500_ethernet_server::readByte()
{
    uint8_t value{};

    spi_read_blocking(
        spi0,
        0x00,
        &value,
        1);

    return value;
}

void w5500_ethernet_server::writeByte(uint8_t value)
{
    spi_write_blocking(
        spi0,
        &value,
        1);
}

void w5500_ethernet_server::readBurst(
    uint8_t *buffer,
    uint16_t length)
{
    spi_read_blocking(
        spi0,
        0x00,
        buffer,
        length);
}

void w5500_ethernet_server::writeBurst(
    uint8_t *buffer,
    uint16_t length)
{
    spi_write_blocking(
        spi0,
        buffer,
        length);
}

// --------------------------------------------------
// MAC address generation
// --------------------------------------------------

void w5500_ethernet_server::generateMacAddress()
{
    pico_unique_board_id_t boardId{};

    pico_get_unique_board_id(&boardId);

    // Locally administered, unicast MAC.
    netInfo_.mac[0] = 0x02;

    for (std::size_t i = 0; i < 5; ++i)
    {
        netInfo_.mac[i + 1] = boardId.id[i + 3];
    }

    netInfo_.dhcp = NETINFO_DHCP;

    std::printf(
        "MAC: %02X:%02X:%02X:%02X:%02X:%02X\n",
        unsigned(netInfo_.mac[0]),
        unsigned(netInfo_.mac[1]),
        unsigned(netInfo_.mac[2]),
        unsigned(netInfo_.mac[3]),
        unsigned(netInfo_.mac[4]),
        unsigned(netInfo_.mac[5]));
}

// --------------------------------------------------
// Hardware initialization
// --------------------------------------------------

bool w5500_ethernet_server::initializeHardware()
{
    spi_init(spi0, SpiBaudrate);

    spi_set_format(
        spi0,
        8,
        SPI_CPOL_0,
        SPI_CPHA_0,
        SPI_MSB_FIRST);

    gpio_set_function(
        PinMiso, GPIO_FUNC_SPI);

    gpio_set_function(
        PinMosi, GPIO_FUNC_SPI);

    gpio_set_function(
        PinSck, GPIO_FUNC_SPI);

    // Chip select is software-controlled.
    gpio_init(PinCs);
    gpio_put(PinCs, 1);
    gpio_set_dir(PinCs, GPIO_OUT);

    // Reset W5500.
    gpio_init(PinRst);
    gpio_put(PinRst, 0);
    gpio_set_dir(PinRst, GPIO_OUT);

    sleep_ms(2);

    gpio_put(PinRst, 1);

    sleep_ms(100);

    // Register SPI callback functions.
    reg_wizchip_cs_cbfunc(
        &w5500_ethernet_server::select,
        &w5500_ethernet_server::deselect);

    reg_wizchip_spi_cbfunc(
        &w5500_ethernet_server::readByte,
        &w5500_ethernet_server::writeByte);

    reg_wizchip_spiburst_cbfunc(
        &w5500_ethernet_server::readBurst,
        &w5500_ethernet_server::writeBurst);

    // Verify physical SPI connectivity.
    const auto version = getVERSIONR();

    std::printf(
        "W5500 VERSIONR: 0x%02X\n",
        unsigned(version));

    if (version != 0x04)
    {
        std::printf("SPI communication failed\n");
        return false;
    }

    // W5500 has eight hardware sockets.
    // Allocate 2 KB per socket in each direction.
    std::array<uint8_t, 8> txSizes{};
    std::array<uint8_t, 8> rxSizes{};

    txSizes.fill(2);
    rxSizes.fill(2);

    if (wizchip_init(
            txSizes.data(),
            rxSizes.data()) != 0)
    {

        std::printf("W5500 init failed\n");
        return false;
    }

    // Program MAC address and initial zero IP.
    wizchip_setnetinfo(&netInfo_);

    return true;
}

// --------------------------------------------------
// Ethernet PHY
// --------------------------------------------------

void w5500_ethernet_server::waitForLink()
{
    std::printf("Waiting for Ethernet link...\n");

    while (!(getPHYCFGR() & PHYCFGR_LNK_ON))
    {
        sleep_ms(250);
    }

    const auto phy = getPHYCFGR();

    std::printf(
        "Ethernet link UP: %s Mbps, %s duplex\n",
        (phy & PHYCFGR_SPD_100)
            ? "100"
            : "10",

        (phy & PHYCFGR_DPX_FULL)
            ? "full"
            : "half");
}

// --------------------------------------------------
// DHCP
// --------------------------------------------------

void w5500_ethernet_server::startDhcp()
{
    std::printf("Starting DHCP client...\n");

    DHCP_init(
        DhcpSocket,
        dhcpBuffer_.data());

    reg_dhcp_cbfunc(
        &w5500_ethernet_server::dhcpAssignedCallback,
        &w5500_ethernet_server::dhcpAssignedCallback,
        &w5500_ethernet_server::dhcpConflictCallback);
}

// Called from the timer interrupt.
// Do NOT access SPI or print from here.
bool w5500_ethernet_server::dhcpTimerCallback(
    repeating_timer_t *)
{
    DHCP_time_handler();

    return true;
}

// Called synchronously by DHCP_run().
void w5500_ethernet_server::dhcpAssignedCallback()
{
    instance_->applyDhcpConfiguration();
}

void w5500_ethernet_server::dhcpConflictCallback()
{
    instance_->handleDhcpConflict();
}

void w5500_ethernet_server::applyDhcpConfiguration()
{
    getIPfromDHCP(netInfo_.ip);
    getSNfromDHCP(netInfo_.sn);
    getGWfromDHCP(netInfo_.gw);
    getDNSfromDHCP(netInfo_.dns);

    netInfo_.dhcp = NETINFO_DHCP;

    wizchip_setnetinfo(&netInfo_);

    std::printf("\nDHCP configuration acquired\n");

    printIp("IP address", netInfo_.ip);
    printIp("Subnet mask", netInfo_.sn);
    printIp("Gateway", netInfo_.gw);
    printIp("DNS", netInfo_.dns);

    std::printf(
        "Lease: %lu seconds\n",
        static_cast<unsigned long>(
            getDHCPLeasetime()));

    dhcpReady_ = true;
    reopenUdp_ = true;
}

void w5500_ethernet_server::handleDhcpConflict()
{
    std::printf("DHCP IP address conflict\n");

    dhcpReady_ = false;
    reopenUdp_ = false;

    // Stop using the conflicting address.
    std::array<uint8_t, 4> zeroIp{};

    setSIPR(zeroIp.data());
}

// --------------------------------------------------
// UDP socket
// --------------------------------------------------

bool w5500_ethernet_server::openUdpSocket()
{
    const auto result = ::socket(
        UdpSocket,
        Sn_MR_UDP,
        UdpPort,
        0);

    if (result != UdpSocket)
    {
        std::printf(
            "socket() failed: %d\n",
            int(result));

        return false;
    }

    std::printf(
        "UDP echo server listening on port %u\n",
        unsigned(UdpPort));

    return true;
}

void w5500_ethernet_server::closeUdpSocket()
{
    if (udpOpened_)
    {
        ::close(UdpSocket);
        udpOpened_ = false;
    }
}

std::optional<datagram> w5500_ethernet_server::pollUdp()
{
    if (getSn_RX_RSR(UdpSocket) == 0)
    {
        return std::nullopt;
    }

    std::array<uint8_t, 4> senderIp{};

    uint16_t senderPort{};

    const auto received = ::recvfrom(
        UdpSocket,
        udpBuffer_.data(),
        static_cast<uint16_t>(
            udpBuffer_.size()),
        senderIp.data(),
        &senderPort);

    if (received < 0)
    {
        std::printf(
            "recvfrom() failed: %ld\n",
            static_cast<long>(received));

        return std::nullopt;
    }

    if (received == 0)
    {
        return std::nullopt;
    }

    std::printf(
        "RX: %ld bytes from "
        "%u.%u.%u.%u:%u\n",

        static_cast<long>(received),

        unsigned(senderIp[0]),
        unsigned(senderIp[1]),
        unsigned(senderIp[2]),
        unsigned(senderIp[3]),

        unsigned(senderPort));

    datagram result(senderIp, senderPort,
                    std::array<uint8_t, 4>{netInfo_.ip[0], netInfo_.ip[1], netInfo_.ip[2], netInfo_.ip[3]}, 
                    UdpPort);
    std::copy(udpBuffer_.data(), udpBuffer_.data() + received, &result[0]);

/**/
    // Echo the received payload back to sender.
    /*
    const auto sent = ::sendto(
        UdpSocket,
        udpBuffer_.data(),
        static_cast<uint16_t>(received),
        senderIp.data(),
        senderPort);

    if (sent < 0)
    {
        std::printf(
            "sendto() failed: %ld\n",
            static_cast<long>(sent));
    }
    else
    {
        std::printf(
            "TX: %ld bytes\n",
            static_cast<long>(sent));
    }*/

    return result;
}

// --------------------------------------------------
// Utilities
// --------------------------------------------------

void w5500_ethernet_server::printIp(
    const char *label,
    const uint8_t *ip)
{
    std::printf(
        "%s: %u.%u.%u.%u\n",
        label,
        unsigned(ip[0]),
        unsigned(ip[1]),
        unsigned(ip[2]),
        unsigned(ip[3]));
}
