#include "w5500_ethernet_server.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "pico/unique_id.h"
#include "hardware/spi.h"
#include <iostream>
#include <array>
#include <cstdint>
#include <cstdio>
#include "version.h"
#include "logger.h"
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
        trainman::log_error << "Failed to create DHCP timer" << std::endl;
        return false;
    }
    trainman::log_regular << trainman::version::ascii_hline << std::endl;
    return true;
}

bool w5500_ethernet_server::ready() const
{
    return dhcpReady_ && udpOpened_;
}
        std::optional<std::pair<ip_address, udp_port>> w5500_ethernet_server::get_ip_udp()
        {
            if (!self_ip_address)
            {
                return std::nullopt;
            }
            else
            {
                return std::make_pair(self_ip_address.value(), UdpPort);
            }
        }

std::optional<datagram> w5500_ethernet_server::poll_impl()
{
    // Advance DHCP negotiation / renewal.
    const auto status = DHCP_run();

    if (status == DHCP_FAILED ||
        status == DHCP_STOPPED)
    {

        trainman::log_error << "DHCP failed; restarting" << std::endl;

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

bool w5500_ethernet_server::write_impl( datagram &_datagram)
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
        trainman::log_error << "sendto() failed: " << sent << std::endl;

        return false;
    }
    else
    {
        trainman::log_debug << "Sent " << sent << " bytes to " << _datagram.get_recipent_ip().str() << ":" << _datagram.get_recipient_udp_port() << std::endl;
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

    trainman::log_info << "Generated MAC address from board ID: "
              << std::hex << unsigned(netInfo_.mac[0])
              << ":" << unsigned(netInfo_.mac[1])
              << ":" << unsigned(netInfo_.mac[2])
              << ":" << unsigned(netInfo_.mac[3])
              << ":" << unsigned(netInfo_.mac[4])
              << ":" << unsigned(netInfo_.mac[5])
              << std::dec << std::endl;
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

    trainman::log_info << "W5500 VERSION: " << unsigned(version) << std::endl;
    ;

    if (version != 0x04)
    {
        trainman::log_error << "W5500 VERSION mismatch: expected 0x04, got 0x" << std::hex << unsigned(version)
                  << "SPI communication failed" << std::dec << std::endl;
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
        trainman::log_error << "W5500 init failed" << std::endl;
        return false;
    }

    // Program MAC address and initial zero IP.
    wizchip_setnetinfo(&netInfo_);

    return true;
}

// --------------------------------------------------
// Ethernet PHY
// --------------------------------------------------


void diagnose_phy() {
    const uint8_t phy = getPHYCFGR();

trainman::log_debug << "PHYCFGR = " << ( (int)phy) << std::endl;
    trainman::log_debug << "PHY reset released: "<<(
                (phy & 0x80) ? "YES" : "NO" )<< std::endl;
    trainman::log_debug << "Mode source: "<<(
                (phy & 0x40) ? "REGISTER" : "HARDWARE")<< std::endl;
    trainman::log_debug << "Operating mode: "<< (
                (phy >> 3) & 0x07 )<< std::endl;
    trainman::log_debug << "Link: "<<(
                (phy & 0x01) ? "UP" : "DOWN") << std::endl;
}

void restart_phy() {
    // Select software-controlled, all-capable
    // auto-negotiation mode.
    setPHYCFGR(0xF8);

    // Reset the PHY.
    setPHYCFGR(0x78);
    sleep_ms(10);

    // Release reset.
    setPHYCFGR(0xF8);

    // Allow time for Ethernet auto-negotiation.
    sleep_ms(2000);

    diagnose_phy();
}

void w5500_ethernet_server::waitForLink()
{
    trainman::log_info << "Waiting for Ethernet link..." << std::endl;

    
    while (!(getPHYCFGR() & PHYCFGR_LNK_ON))
    {

      restart_phy();
      sleep_ms(250);
    }

    const auto phy = getPHYCFGR();

    trainman::log_info << "PHYCFGR: 0x" << std::hex << unsigned(getPHYCFGR()) << std::dec << std::endl;

    trainman::log_info << "Ethernet link established: "
              << ((phy & PHYCFGR_SPD_100)
                      ? "100"
                      : "10")
              << "Mbps, "
              << ((phy & PHYCFGR_DPX_FULL)
                      ? "full"
                      : "half")
              << "duplex"
              << std::endl;
}

// --------------------------------------------------
// DHCP
// --------------------------------------------------

void w5500_ethernet_server::startDhcp()
{
    trainman::log_info << "Starting DHCP client... startDhcp(): DHCP_init()..." << std::endl;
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
    trainman::log_regular << trainman::version::ascii_hline << std::endl;

    trainman::log_info << "DHCP configuration acquired" << std::endl;

    printIp("IP address", netInfo_.ip);
    printIp("Subnet mask", netInfo_.sn);
    printIp("Gateway", netInfo_.gw);
    printIp("DNS", netInfo_.dns);

    //self_ip_address   = ip_address(netInfo_.ip);
    //std::optional<ip_address> new_self_address();
    self_ip_address.emplace(std::to_array(netInfo_.ip));//  .swap(new_self_address);
    trainman::log_info << "DHCP lease time: " << getDHCPLeasetime() << " seconds" << std::endl;
    trainman::log_regular << trainman::version::ascii_hline << std::endl;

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
        trainman::log_error << "socket() failed: " << int(result) << std::endl;
        return false;
    }

    trainman::log_info << "UDP socket opened on port " << UdpPort << std::endl;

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

    std::array<uint8_t, 4> sender_ip{};

    uint16_t sender_port{};

    const auto received = ::recvfrom(
        UdpSocket,
        udpBuffer_.data(),
        static_cast<uint16_t>(
            udpBuffer_.size()),
        sender_ip.data(),
        &sender_port);

    if (received < 0)
    {
        trainman::log_error << "recvfrom() failed: " << received << std::endl;
        return std::nullopt;
    }

    if (received == 0)
    {
        return std::nullopt;
    }
    trainman::ip_address sender_ip_addr(sender_ip);
    trainman::udp_port sender_udp_port(sender_port);
    trainman::log_error << "Received " << received << " bytes from "
              << sender_ip_addr.str() << ':' << sender_udp_port << std::endl;

    datagram result(sender_ip_addr, sender_udp_port,
                    std::array<uint8_t, 4>{netInfo_.ip[0], netInfo_.ip[1], netInfo_.ip[2], netInfo_.ip[3]},
                    UdpPort);
    std::copy(udpBuffer_.data(), udpBuffer_.data() + received, &result[0]);

    if (!result.payload()->validate())
    {
        trainman::log_warn << "Received datagram failed validation" << std::endl;
        return std::nullopt;
    } else {
        trainman::log_info << "Received datagram passed validation" << std::endl;
        return result;
    }
}

// --------------------------------------------------
// Utilities
// --------------------------------------------------

void w5500_ethernet_server::printIp(
    const char *label,
    const uint8_t *ip)
{
    trainman::log_info << label << ": "
              << unsigned(ip[0]) << '.'
              << unsigned(ip[1]) << '.'
              << unsigned(ip[2]) << '.'
              << unsigned(ip[3]) << std::endl;
}

        std::optional<ip_address> w5500_ethernet_server::self_ip_address;
