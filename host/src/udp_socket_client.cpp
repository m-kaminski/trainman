

#include <iostream>
#include "train_semaphore.h"
#include "udp_socket_client.h"

#include "client.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include "version.h"

bool trainman::udp_socket_client::initialize()
{
    _fd = socket(AF_INET, SOCK_DGRAM, 0);
    return (_fd > 0);
}
std::optional<trainman::datagram> trainman::udp_socket_client::poll()
{
    trainman::version::print_header("CLI Command Client");

    std::array<std::uint8_t, 256> buffer{};

    const auto received = ::recv(
        _fd,
        buffer.data(),
        buffer.size(),
        0);

    if (received < 0)
    {    
        if (errno != EAGAIN)
            std::cout <<  "Failure to Recv: " << received << " Errno: " << errno << std::endl;
        return std::nullopt;
    }

    std::cout <<  "Received" << received << " bytes" << std::endl;


    trainman::ip_address ip_addr;
    trainman::udp_port udp_port;
    // avoid uninitialized soon
    datagram result(ip_addr, udp_port,ip_addr, udp_port);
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

        std::perror("setsockopt");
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

        std::fprintf(
            stderr,
            "Invalid IPv4 address\n");

        return 1;
    }

    // UDP connect() sets the default peer.
    // It does not establish a TCP-style connection.
    if (::connect(
            _fd,
            reinterpret_cast<sockaddr *>(&destination),
            sizeof(destination)) < 0)
    {

        std::perror("connect");
        return 1;
    }

    // Serialize using our common library.
    // const auto packet =
    //   protocol::encode(request);

    std::printf(
        "Sending %u bytes to %s:%u\n",
        _datagram.get_size(),
        _datagram.get_recipent_ip().str().c_str(),
        unsigned(_datagram.get_recipient_udp_port()));

    const auto sent = ::send(
        _fd,
        _datagram.raw_data(),
        _datagram.get_size(),
        0);

    if (sent != static_cast<ssize_t>(_datagram.get_size()))
    {
        std::perror("send");
        return 1;
    }

    return true;
}
bool trainman::udp_socket_client::ready() const
{
    return true;
}
