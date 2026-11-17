#pragma once

#include "networking_primitives.h"


#include <optional>
#include "datagram.h"

namespace trainman {

    class client
    {
    public:
        virtual bool initialize() = 0;
        virtual std::optional<datagram> poll() = 0;
        virtual bool write(const datagram &_datagram) = 0;
        virtual bool ready() const = 0;
    };

}