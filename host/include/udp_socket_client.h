
#pragma once
#include <iostream>
#include "train_semaphore.h"
#include "client.h"
#include <array>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <sstream>
namespace trainman {
class udp_socket_client : public trainman::client
{

public:
    virtual bool initialize();
    virtual std::optional<trainman::datagram> poll_impl();
    virtual bool write_impl( trainman::datagram &_datagram);
    virtual bool ready() const;

private:
    int fd;
    trainman::udp_port my_udp_port;

};
}