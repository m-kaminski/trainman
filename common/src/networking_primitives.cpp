#include "networking_primitives.h"
#include <sstream>
#include <iostream>
#include <cassert>

trainman::ip_address::ip_address(const std::string &_a)
{
    std::fill(bytes.begin(), bytes.end(), 0);
    int byte_idx = 0;
    const char *c = _a.c_str();
    do
    {
        if (*c == '.')
        {
            byte_idx++;
            assert(byte_idx<4);
        }
        else
        {
            bytes[byte_idx] *= 10;
            bytes[byte_idx] += *c - '0';
        }
    } while (*++c);
}
const std::string trainman::ip_address::str() const
{
    std::stringstream ss_iaddr;
    ss_iaddr << (int)bytes[0] << '.'
             << (int)bytes[1] << '.'
             << (int)bytes[2] << '.'
             << (int)bytes[3];
    std::cout << "ADDR: " << ss_iaddr.str() << std::endl;
    return ss_iaddr.str();
}