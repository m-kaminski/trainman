#pragma once
#include <cstdint>
#include <array>

namespace trainman {

    using ip_address = std::array<uint8_t, 4>;
    using udp_port = uint16_t;
}