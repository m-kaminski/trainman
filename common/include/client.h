#pragma once

#include "networking_primitives.h"

#include <optional>
#include "datagram.h"

namespace trainman
{

    class client
    {
    public:
        virtual bool initialize() = 0;
        virtual bool ready() const = 0;

        virtual std::optional<datagram> poll();
        virtual bool write(datagram &_datagram);

    protected:
        virtual std::optional<datagram> poll_impl() = 0;
        virtual bool write_impl(datagram &_datagram) = 0;
    };

}