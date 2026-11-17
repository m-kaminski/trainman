#include "datagram.h"
#include <algorithm>
#include <numeric>

bool trainman::datagram_payload_struct::validate() const
{
    // 1 verify everything that prepare sets 
    // 2 verify that message_code represents a supported message type
    // 3 invoke validator specific to a message type
    return true;
}

void trainman::datagram_payload_struct::prepare(uint32_t _message_code)
{
    message_code = _message_code;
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