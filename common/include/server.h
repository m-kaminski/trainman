#pragma once
#include <optional>
#include "datagram.h"
#include "networking_primitives.h"

namespace trainman
{

    class server
    {
    public:
        virtual bool initialize() = 0;
        virtual bool ready() const = 0;
        virtual std::optional<datagram> poll();
        virtual bool write(datagram &_datagram);
        virtual std::optional< std::pair<ip_address, udp_port> > get_ip_udp() = 0;

    protected:
        virtual std::optional<datagram> poll_impl() = 0;
        virtual bool write_impl(datagram &_datagram) = 0;
    };

}