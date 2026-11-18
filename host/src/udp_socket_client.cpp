

#include <iostream>
#include "train_semaphore.h"
#include "udp_socket_client.h"
#include <algorithm>

#include "client.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <sstream>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>

#if defined(__linux__)
constexpr int option = IP_PKTINFO;
#elif defined(__APPLE__)
constexpr int option = IP_RECVDSTADDR;
#else
#error Unsupported platform
#endif

bool trainman::udp_socket_client::initialize()
{
    _fd = socket(AF_INET, SOCK_DGRAM, 0);
    return (_fd > 0);
}

std::optional<trainman::datagram> trainman::udp_socket_client::poll()
{

    std::array<std::uint8_t, 256> buffer{};

    sockaddr_in sender{};
    socklen_t sender_len = sizeof(sender);
    ssize_t received = recvfrom(
        _fd,
        buffer.data(),
        buffer.size(),
        0,
        reinterpret_cast<sockaddr *>(&sender),
        &sender_len);

    if (received < 0)
    {
        if (errno != EAGAIN)
            std::cout << "Failure to Recvfrom: " << received << " Errno: " << errno << std::endl;
        return std::nullopt;
    }

    /// find out what the sender's IP address is
    uint8_t *arr_ptr = reinterpret_cast<uint8_t *>(&sender.sin_addr);

    trainman::ip_address sender_ip_addr(std::array<uint8_t, 4>{arr_ptr[0], arr_ptr[1], arr_ptr[2], arr_ptr[3]});
    trainman::udp_port sender_udp_port(ntohs(sender.sin_port));

    std::cout << "Received " << received << " bytes from "
              << sender_ip_addr.str() << ':' << sender_udp_port << std::endl;

    // One pair should actually be initialized with our receiving address...
    datagram result(sender_ip_addr, sender_udp_port, sender_ip_addr, sender_udp_port);
    std::copy(buffer.data(), buffer.data() + received, &result[0]);
    return result;
}

bool trainman::udp_socket_client::write(const trainman::datagram &_datagram)
{

    // Configure a receive timeout.
    timeval timeout{};
    timeout.tv_sec = 3;

    if (::setsockopt(
            _fd,
            SOL_SOCKET,
            SO_RCVTIMEO,
            &timeout,
            sizeof(timeout)) < 0)
    {
        std::cout << "Failed to set receive timeout" << std::endl;
        return 1;
    }

    sockaddr_in destination{};

    destination.sin_family = AF_INET;

    destination.sin_port =
        htons(_datagram.get_recipient_udp_port());
    if (::inet_pton(
            AF_INET,
            _datagram.get_recipent_ip().str().c_str(),
            // argv[1],
            &destination.sin_addr) != 1)
    {

        std::cout << "Invalid IPv4 address: "
                  << _datagram.get_recipent_ip().str() << std::endl;

        return 1;
    }

    // UDP connect() sets the default peer.
    // It does not establish a TCP-style connection.
    if (::connect(
            _fd,
            reinterpret_cast<sockaddr *>(&destination),
            sizeof(destination)) < 0)
    {
        std::cout << "failed to connect to " << _datagram.get_recipent_ip().str() << ":" << _datagram.get_recipient_udp_port() << std::endl;
        return 1;
    }

    std::cout << "Sending " << _datagram.get_size() << "bytes datagram to " << _datagram.get_recipent_ip().str() << ":" << _datagram.get_recipient_udp_port() << std::endl;

    const auto sent = ::send(
        _fd,
        _datagram.raw_data(),
        _datagram.get_size(),
        0);

    if (sent != static_cast<ssize_t>(_datagram.get_size()))
    {
        std::cout << "Failed to send datagram. Sent: " << sent << " Expected: " << _datagram.get_size() << std::endl;
        return 1;
    }

    return true;
}
bool trainman::udp_socket_client::ready() const
{
    return true;
}
