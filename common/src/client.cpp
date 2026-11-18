#include "client.h"

#include "datagram.h"
#include <optional>
#include <iostream>

std::optional<trainman::datagram> trainman::client::poll()
{
    auto result = poll_impl();
    if (result)
    {
        const trainman::datagram_payload_struct *msg = result->payload();
        if (!msg->validate())
        {
            std::cout << "Received invalid datagram" << std::endl;
            return std::nullopt;
        }
        else
        {
            return result;
        }
    }
    return std::nullopt;
}

bool trainman::client::write(trainman::datagram &_datagram)
{
    _datagram.payload()->prepare();
    if (!write_impl(_datagram))
    {
        std::cout << "Failed to send datagram" << std::endl;
        return false;
    } else {
        return true;
    }
}