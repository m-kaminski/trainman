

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

bool trainman::udp_socket_client::initialize()
{
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd <= 0)
    {
        std::cout << "Failed to create UDP socket" << std::endl;
        return false;
    }

    sockaddr_in local{};
    socklen_t len = sizeof(local);

    int result = getsockname(fd, (sockaddr *)&local, &len);
    if (result < 0)
    {
        std::cout << "Failed to get local socket name" << std::endl;
        return false;
    }
    // ntohs(local.sin_port) == 0

    // Explicitly request any available local port.
    local.sin_family = AF_INET;
    local.sin_addr.s_addr = htonl(INADDR_ANY);
    local.sin_port = htons(0);

    result = bind(fd, (sockaddr *)&local, sizeof(local));
    if (result < 0)
    {
        std::cout << "Failed to bind UDP socket" << std::endl;
        return false;
    }

    // The OS has now assigned a port.

    len = sizeof(local);
    result = getsockname(fd, (sockaddr *)&local, &len);
    if (result < 0)
    {
        std::cout << "Failed to get local socket name after bind" << std::endl;
        return false;
    }

    my_udp_port = ntohs(local.sin_port);

    int enabled = 1;

#if defined(__linux__)
    constexpr int option = IP_PKTINFO;
#elif defined(__APPLE__)
    constexpr int option = IP_RECVDSTADDR;
#else
#error Unsupported platform
#endif

    if (setsockopt(fd, IPPROTO_IP, option,
                   &enabled, sizeof(enabled)) < 0)
    {
        std::cout << "Failed to get enable receiving IP address reporting" << std::endl;
        return false;
    }

    return true;
}

std::optional<trainman::datagram> trainman::udp_socket_client::poll_impl()
{

    std::array<std::uint8_t, 256> buffer{};

    // Sender
    sockaddr_in sender{};

    // Datagram payload
    iovec iov{
        .iov_base = buffer.data(),
        .iov_len = buffer.size()};

    // Ancillary data
    alignas(cmsghdr) char control[256]{};

    msghdr msg{};
    msg.msg_name = &sender;
    msg.msg_namelen = sizeof(sender);
    msg.msg_iov = &iov;
    msg.msg_iovlen = 1;
    msg.msg_control = control;
    msg.msg_controllen = sizeof(control);

    ssize_t received = recvmsg(fd, &msg, 0);

    if (received < 0)
    {
        if (errno != EAGAIN)
            std::cout << "Failure to recvmsg: " << received << " Errno: " << errno << std::endl;
        return std::nullopt;
    }

    // find out what the sender's IP address is
    uint8_t *arr_ptr = reinterpret_cast<uint8_t *>(&sender.sin_addr);

    trainman::ip_address sender_ip_addr(std::array<uint8_t, 4>{arr_ptr[0], arr_ptr[1], arr_ptr[2], arr_ptr[3]});
    trainman::udp_port sender_udp_port(ntohs(sender.sin_port));

    // Find out on which IP address we received the message:
    std::array<uint8_t, 4> destination{0, 0, 0, 0};
    bool destination_found = false;

    for (cmsghdr *cmsg = CMSG_FIRSTHDR(&msg);
         cmsg != nullptr;
         cmsg = CMSG_NXTHDR(&msg, cmsg))
    {

        if (cmsg->cmsg_level != IPPROTO_IP)
            continue;

#if defined(__linux__)
        if (cmsg->cmsg_type == IP_PKTINFO)
        {
            auto *info = reinterpret_cast<in_pktinfo *>(
                CMSG_DATA(cmsg));

            std::memcpy(destination.data(), &info->ipi_addr, sizeof(destination));
            destination_found = true;
        }
#elif defined(__APPLE__)
        if (cmsg->cmsg_type == IP_RECVDSTADDR)
        {
            std::memcpy(destination.data(), CMSG_DATA(cmsg),
                        sizeof(destination));
            destination_found = true;
        }
#endif
    }

    if (msg.msg_flags & MSG_CTRUNC)
    {
        // Ancillary data was truncated: don't trust it.
        destination_found = false;
    }

    if (!destination_found)
    {
        std::cout << "Failed to determine destination IP address" << std::endl;
    }

    trainman::ip_address recipient_ip_address(destination);

    std::cout << "Received " << received << " bytes at "
              << recipient_ip_address.str() << ':' << my_udp_port
              << ", from "
              << sender_ip_addr.str() << ':' << sender_udp_port << std::endl;

    // One pair should actually be initialized with our receiving address...
    datagram result(sender_ip_addr, sender_udp_port, recipient_ip_address, my_udp_port);
    std::copy(buffer.data(), buffer.data() + received, &result[0]);

    return result;
}

bool trainman::udp_socket_client::write_impl( trainman::datagram &_datagram)
{

    // Configure a receive timeout.
    timeval timeout{};
    timeout.tv_sec = 3;

    if (::setsockopt(
            fd,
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
            fd,
            reinterpret_cast<sockaddr *>(&destination),
            sizeof(destination)) < 0)
    {
        std::cout << "failed to connect to " << _datagram.get_recipent_ip().str() << ":" << _datagram.get_recipient_udp_port() << std::endl;
        return 1;
    }

    std::cout << "Sending " << _datagram.get_size() << "bytes datagram to " << _datagram.get_recipent_ip().str() << ":" << _datagram.get_recipient_udp_port() << std::endl;

    const auto sent = ::send(
        fd,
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
