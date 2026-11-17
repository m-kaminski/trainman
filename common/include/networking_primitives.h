#pragma once
#include <cstdint>
#include <array>
#include <string>

namespace trainman {

    //using ip_address = std::array<uint8_t, 4>;
    using udp_port = uint16_t;

    class ip_address {
        public: 
        ip_address(){}
        ip_address(const std::string& _a);
        ip_address(const std::array<uint8_t, 4> & _d) : bytes(_d) {}
        const uint8_t * data() const {return bytes.data();}
        const std::string str() const;
        private:
        std::array<uint8_t, 4> bytes;
    };
}