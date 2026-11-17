#include <iostream>
#include "train_semaphore.h"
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
// --------------------------------------------------
// Application entry point
// --------------------------------------------------

class udp_socket_client : public trainman::client
{

public:
    virtual bool initialize();
    virtual std::optional<trainman::datagram> poll();
    virtual bool write(const trainman::datagram &_datagram);
    virtual bool ready() const;

private:
    int _fd;
};

bool udp_socket_client::initialize()
{
    _fd = socket(AF_INET, SOCK_DGRAM, 0);
     return (_fd>0);
}
std::optional<trainman::datagram> udp_socket_client::poll()
{
    return std::nullopt;
}
bool udp_socket_client::write(const trainman::datagram &_datagram)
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

    std::array<std::uint8_t, 256> buffer{};

    const auto received = ::recv(
        _fd,
        buffer.data(),
        buffer.size(),
        0);

    if (received < 0)
    {
        std::perror("recv");
        return 1;
    }

    std::printf(
        "Received %zd bytes\n",
        received);

    std::printf("PASS: Trainman UDP round trip\n");
    return true;
}
bool udp_socket_client::ready() const
{
    return true;
}

int main(int argc, char ** argv)
{
    if (argc < 4) {
        std::cout << "Usage: " << argv[0] << " <IP_ADDR> <color> <on/off>" <<std::endl;
        return 1;
    }
    trainman::ip_address i1, i2(argv[1]);
    trainman::udp_port u1(20), u2(50000);
    trainman::datagram d(i1,u1,i2,u2);
    trainman::datagram_payload_struct msg;
    msg.message_code = (uint32_t)trainman::message_enum::set_train_semaphore;
    msg.message.set_train_semaphore.color_id = std::stoi(argv[2]);
    msg.message.set_train_semaphore.state_id = std::stoi(argv[3]);
    udp_socket_client c;
    c.initialize();
    std::memcpy(const_cast<uint8_t*>(d.raw_data()), &msg, 256);
    c.write(d);
    trainman::train_semaphore s1;
    std::cout << "train_semaphore: " << s1
              << std::endl;
              return 0;
}
