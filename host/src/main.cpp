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
    return (_fd > 0);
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

int main(int argc, char **argv)
{
    if (argc < 4)
    {
        std::cout << "Usage: " << argv[0] << " <IP_ADDR> <color> <on/off>" << std::endl;
        return 1;
    }
    trainman::ip_address ip_addr(argv[1]);
    trainman::udp_port udp_port(50000);
    trainman::datagram_payload_struct msg;

    trainman::train_semaphore_light_color color_setting = trainman::train_semaphore_light_color::undefined;
    trainman::train_semaphore_light_state state_setting;

    // parse color
    std::string color_str(argv[2]);
    for (int i = 0; i < static_cast<int>(trainman::train_semaphore_light_color::max_value); ++i)
    {
        std::stringstream ss;
        auto tmp_color = static_cast<trainman::train_semaphore_light_color>(i);
        ss << tmp_color;
        if (ss.str() == color_str)
        {
            color_setting = tmp_color;
        }
    }
    if (color_setting == trainman::train_semaphore_light_color::undefined)
    {
        std::cout << "Incorrect color setting: " << color_str << std::endl;
        return 1;
    }

    // parse state
    std::string state_str(argv[3]);
    if (state_str == "on")
    {
        state_setting.set_state(true);
    }
    else if (state_str == "off")
    {
        state_setting.set_state(false);
    }
    else
    {
        std::cout << "Incorrect state setting: " << state_setting << std::endl;
        return 1;
    }

    // generate message
    msg.message_code = (uint32_t)trainman::message_enum::set_train_semaphore;
    new (&msg.message.set_train_semaphore) trainman::message_set_train_semaphore(100,
                                                                                 color_setting,
                                                                                 state_setting);

    // generate datagram
    trainman::datagram d(ip_addr, udp_port, &msg);

    // start client
    udp_socket_client c;
    c.initialize();
    std::memcpy(const_cast<uint8_t *>(d.raw_data()), &msg, 256);
    c.write(d);
    
    return 0;
}
