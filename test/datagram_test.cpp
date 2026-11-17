#include <gtest/gtest.h>

#include "datagram.h"

#include <array>
#include <cstdint>

#ifdef _WIN32
    #include <winsock2.h>
    #include <ws2tcpip.h>
    #pragma comment(lib, "ws2_32.lib")
#else
    #include <arpa/inet.h>
#endif

TEST(DatagramTest, DataSizes)
{
    trainman::ip_address i1, i2;
    trainman::udp_port u1, u2;
    trainman::datagram d(i1, u1, i2, u2);
    EXPECT_EQ(d.get_size(), 256);
    trainman::datagram_payload_struct dps;
    EXPECT_EQ(sizeof(dps), 256);
}

TEST(DatagramTest, AddrConversionInitStr)
{
    trainman::ip_address i1("11.12.13.144");

    EXPECT_EQ(i1.data()[0], 11);
    EXPECT_EQ(i1.data()[1], 12);
    EXPECT_EQ(i1.data()[2], 13);
    EXPECT_EQ(i1.data()[3], 144);
    EXPECT_EQ(i1.str(), "11.12.13.144");
}

TEST(DatagramTest, AddrConversionInitArr)
{
    trainman::ip_address i1(std::array<uint8_t, 4>{11, 233, 13, 144});

    EXPECT_EQ(i1.data()[0], 11);
    EXPECT_EQ(i1.data()[1], 233);
    EXPECT_EQ(i1.data()[2], 13);
    EXPECT_EQ(i1.data()[3], 144);
    EXPECT_EQ(i1.str(), "11.233.13.144");
}


TEST(DatagramTest, AddrConversionEquivInetPton)
{
    std::array<uint8_t, 4> bytes;
    inet_pton(AF_INET, "199.222.1.4", bytes.data());

    trainman::ip_address i1(bytes);

    EXPECT_EQ(i1.data()[0], 199);
    EXPECT_EQ(i1.data()[1], 222);
    EXPECT_EQ(i1.data()[2], 1);
    EXPECT_EQ(i1.data()[3], 4);
    EXPECT_EQ(i1.str(), "199.222.1.4");
}


TEST(DatagramTest, AddrSwap)
{
    trainman::ip_address i1(std::array<uint8_t, 4>{1, 2, 3, 4}), i2(std::array<uint8_t, 4>{11, 12, 13, 14});
    trainman::udp_port u1(20), u2(30);
    trainman::datagram d(i1, u1, i2, u2);

    EXPECT_EQ(d.get_sender_udp_port(), 20);
    EXPECT_EQ(d.get_recipient_udp_port(), 30);
    EXPECT_EQ(d.get_sender_ip().data()[0], 1);
    EXPECT_EQ(d.get_sender_ip().data()[1], 2);
    EXPECT_EQ(d.get_sender_ip().data()[2], 3);
    EXPECT_EQ(d.get_sender_ip().data()[3], 4);
    EXPECT_EQ(d.get_recipent_ip().data()[0], 11);
    EXPECT_EQ(d.get_recipent_ip().data()[1], 12);
    EXPECT_EQ(d.get_recipent_ip().data()[2], 13);
    EXPECT_EQ(d.get_recipent_ip().data()[3], 14);

    d.swap_ip();

    EXPECT_EQ(d.get_sender_udp_port(), 30);
    EXPECT_EQ(d.get_recipient_udp_port(), 20);
    EXPECT_EQ(d.get_sender_ip().data()[0], 11);
    EXPECT_EQ(d.get_sender_ip().data()[1], 12);
    EXPECT_EQ(d.get_sender_ip().data()[2], 13);
    EXPECT_EQ(d.get_sender_ip().data()[3], 14);
    EXPECT_EQ(d.get_recipent_ip().data()[0], 1);
    EXPECT_EQ(d.get_recipent_ip().data()[1], 2);
    EXPECT_EQ(d.get_recipent_ip().data()[2], 3);
    EXPECT_EQ(d.get_recipent_ip().data()[3], 4);
}
