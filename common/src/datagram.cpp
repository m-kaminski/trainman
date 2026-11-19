#include "datagram.h"
#include <algorithm>
#include <numeric>
#include <iostream>
#include "logger.h"

bool trainman::datagram_payload_struct::validate() const
{
    if (format != 1)
    {
        log_error << "Invalid format: " << format << std::endl;
        return false;
    }
    if (magic != datagram_magic_number)
    {
        log_error << "Invalid magic: " << magic << std::endl;
        return false;
    }
    if (compute_checksum() != checksum)
    {
        log_error << "Invalid checksum: " << checksum << " computed: " << compute_checksum() << std::endl;
        return false;
    }
    return true;
}

void trainman::datagram_payload_struct::prepare()
{
    magic = datagram_magic_number;
    version = 1;
    format = 1;
    checksum = compute_checksum();
}

uint32_t trainman::datagram_payload_struct::compute_checksum() const
{
    uint8_t *ptr8 = (uint8_t*)(this);
    uint32_t *ptr = (uint32_t *)(ptr8);
    return std::accumulate(ptr + 2, ptr + 64, 0, std::bit_xor<>());
}