#include "networking_primitives.h"
#include <sstream>
#include <iostream>
#include <arpa/inet.h>

trainman::ip_address::ip_address(const std::string &_a)
{

    inet_pton(AF_INET, _a.c_str(), bytes.data());
}
const std::string trainman::ip_address::str() const
{
    std::stringstream ss_iaddr;
    ss_iaddr << (int)bytes[0] << '.'
             << (int)bytes[1] << '.'
             << (int)bytes[2] << '.'
             << (int)bytes[3];
    std::cout << "ADDR: " << ss_iaddr.str()  << std::endl;
    return ss_iaddr.str();
}