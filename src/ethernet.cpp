#include "ethernet.h"
#include "pico/stdlib.h"
#include "pico/time.h"
#include "pico/unique_id.h"
#include "hardware/spi.h"
#include <array>
#include <cstdint>
#include <cstdio>

extern "C" {
#include "wizchip_conf.h"
#include "w5500.h"
#include "socket.h"
#include "dhcp.h"
}


bool EthernetTest::initialize()
    {
        instance_ = this;

        generateMacAddress();

        if (!initializeHardware()) {
            return false;
        }

        waitForLink();

        startDhcp();

        if (!add_repeating_timer_ms(
                -1000,
                &EthernetTest::dhcpTimerCallback,
                nullptr,
                &dhcpTimer_)) {

            std::printf("Failed to create DHCP timer\n");
            return false;
        }

        return true;
    }

    bool EthernetTest::ready() const
    {
        return dhcpReady_ && udpOpened_;
    }

    void EthernetTest::poll()
    {
        // Advance DHCP negotiation / renewal.
        const auto status = DHCP_run();

        if (status == DHCP_FAILED ||
            status == DHCP_STOPPED) {

            std::printf("DHCP failed; restarting\n");

            closeUdpSocket();

            dhcpReady_ = false;
            reopenUdp_ = false;

            DHCP_stop();

            sleep_ms(1000);

            startDhcp();

            return;
        }

        // An address conflict may have invalidated
        // our previous network configuration.
        if (!dhcpReady_) {
            closeUdpSocket();
            return;
        }

        // Open the application socket when DHCP
        // completes or the address changes.
        if (reopenUdp_ || !udpOpened_) {

            closeUdpSocket();

            udpOpened_ = openUdpSocket();

            reopenUdp_ = !udpOpened_;
        }

        if (udpOpened_) {
            pollUdp();
        }
    }


void EthernetTest::select()
    {
        gpio_put(PinCs, 0);
    }

void EthernetTest::deselect()
    {
        gpio_put(PinCs, 1);
    }

    uint8_t EthernetTest::readByte()
    {
        uint8_t value{};

        spi_read_blocking(
            spi0,
            0x00,
            &value,
            1
        );

        return value;
    }

    void EthernetTest::writeByte(uint8_t value)
    {
        spi_write_blocking(
            spi0,
            &value,
            1
        );
    }

    void EthernetTest::readBurst(
        uint8_t* buffer,
        uint16_t length)
    {
        spi_read_blocking(
            spi0,
            0x00,
            buffer,
            length
        );
    }

    void EthernetTest::writeBurst(
        uint8_t* buffer,
        uint16_t length)
    {
        spi_write_blocking(
            spi0,
            buffer,
            length
        );
    }

    // --------------------------------------------------
    // MAC address generation
    // --------------------------------------------------

    void EthernetTest::generateMacAddress()
    {
        pico_unique_board_id_t boardId{};

        pico_get_unique_board_id(&boardId);

        // Locally administered, unicast MAC.
        netInfo_.mac[0] = 0x02;

        for (std::size_t i = 0; i < 5; ++i) {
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
            unsigned(netInfo_.mac[5])
        );
    }

    // --------------------------------------------------
    // Hardware initialization
    // --------------------------------------------------

    bool EthernetTest::initializeHardware()
    {
        spi_init(spi0, SpiBaudrate);

        spi_set_format(
            spi0,
            8,
            SPI_CPOL_0,
            SPI_CPHA_0,
            SPI_MSB_FIRST
        );

        gpio_set_function(
            PinMiso, GPIO_FUNC_SPI
        );

        gpio_set_function(
            PinMosi, GPIO_FUNC_SPI
        );

        gpio_set_function(
            PinSck, GPIO_FUNC_SPI
        );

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
            &EthernetTest::select,
            &EthernetTest::deselect
        );

        reg_wizchip_spi_cbfunc(
            &EthernetTest::readByte,
            &EthernetTest::writeByte
        );

        reg_wizchip_spiburst_cbfunc(
            &EthernetTest::readBurst,
            &EthernetTest::writeBurst
        );

        // Verify physical SPI connectivity.
        const auto version = getVERSIONR();

        std::printf(
            "W5500 VERSIONR: 0x%02X\n",
            unsigned(version)
        );

        if (version != 0x04) {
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
                rxSizes.data()) != 0) {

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

    void EthernetTest::waitForLink()
    {
        std::printf("Waiting for Ethernet link...\n");

        while (!(getPHYCFGR() & PHYCFGR_LNK_ON)) {
            sleep_ms(250);
        }

        const auto phy = getPHYCFGR();

        std::printf(
            "Ethernet link UP: %s Mbps, %s duplex\n",
            (phy & PHYCFGR_SPD_100)
                ? "100" : "10",

            (phy & PHYCFGR_DPX_FULL)
                ? "full" : "half"
        );
    }

    // --------------------------------------------------
    // DHCP
    // --------------------------------------------------

    void EthernetTest::startDhcp()
    {
        std::printf("Starting DHCP client...\n");

        DHCP_init(
            DhcpSocket,
            dhcpBuffer_.data()
        );

        reg_dhcp_cbfunc(
            &EthernetTest::dhcpAssignedCallback,
            &EthernetTest::dhcpAssignedCallback,
            &EthernetTest::dhcpConflictCallback
        );
    }

    // Called from the timer interrupt.
    // Do NOT access SPI or print from here.
    bool EthernetTest::dhcpTimerCallback(
        repeating_timer_t*)
    {
        DHCP_time_handler();

        return true;
    }

    // Called synchronously by DHCP_run().
    void EthernetTest::dhcpAssignedCallback()
    {
        instance_->applyDhcpConfiguration();
    }

    void EthernetTest::dhcpConflictCallback()
    {
        instance_->handleDhcpConflict();
    }

    void EthernetTest::applyDhcpConfiguration()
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
                getDHCPLeasetime()
            )
        );

        dhcpReady_ = true;
        reopenUdp_ = true;
    }

    void EthernetTest::handleDhcpConflict()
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

    bool EthernetTest::openUdpSocket()
    {
        const auto result = ::socket(
            UdpSocket,
            Sn_MR_UDP,
            UdpPort,
            0
        );

        if (result != UdpSocket) {
            std::printf(
                "socket() failed: %d\n",
                int(result)
            );

            return false;
        }

        std::printf(
            "UDP echo server listening on port %u\n",
            unsigned(UdpPort)
        );

        return true;
    }

    void EthernetTest::closeUdpSocket()
    {
        if (udpOpened_) {
            ::close(UdpSocket);
            udpOpened_ = false;
        }
    }

    void EthernetTest::pollUdp()
    {
        if (getSn_RX_RSR(UdpSocket) == 0) {
            return;
        }

        std::array<uint8_t, 4> senderIp{};

        uint16_t senderPort{};

        const auto received = ::recvfrom(
            UdpSocket,
            udpBuffer_.data(),
            static_cast<uint16_t>(
                udpBuffer_.size()
            ),
            senderIp.data(),
            &senderPort
        );

        if (received < 0) {
            std::printf(
                "recvfrom() failed: %ld\n",
                static_cast<long>(received)
            );

            return;
        }

        if (received == 0) {
            return;
        }

        std::printf(
            "RX: %ld bytes from "
            "%u.%u.%u.%u:%u\n",

            static_cast<long>(received),

            unsigned(senderIp[0]),
            unsigned(senderIp[1]),
            unsigned(senderIp[2]),
            unsigned(senderIp[3]),

            unsigned(senderPort)
        );

        // Echo the received payload back to sender.
        const auto sent = ::sendto(
            UdpSocket,
            udpBuffer_.data(),
            static_cast<uint16_t>(received),
            senderIp.data(),
            senderPort
        );

        if (sent < 0) {
            std::printf(
                "sendto() failed: %ld\n",
                static_cast<long>(sent)
            );
        } else {
            std::printf(
                "TX: %ld bytes\n",
                static_cast<long>(sent)
            );
        }
    }

    // --------------------------------------------------
    // Utilities
    // --------------------------------------------------

void EthernetTest::printIp(
        const char* label,
        const uint8_t* ip)
    {
        std::printf(
            "%s: %u.%u.%u.%u\n",
            label,
            unsigned(ip[0]),
            unsigned(ip[1]),
            unsigned(ip[2]),
            unsigned(ip[3])
        );
    }

