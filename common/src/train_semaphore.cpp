
#include "train_semaphore.h"
#include <sstream>

trainman::train_semaphore::train_semaphore() : red(train_semaphore_light_color::red), yellow(train_semaphore_light_color::yellow), green(train_semaphore_light_color::green), semaphore_id(0), i2c_address(0), i2c_bus(0), port(0)
{
}
trainman::train_semaphore::train_semaphore(uint32_t _id) : red(train_semaphore_light_color::red), yellow(train_semaphore_light_color::yellow), green(train_semaphore_light_color::green), semaphore_id(_id), i2c_address(0), i2c_bus(0), port(0)
{
}
trainman::train_semaphore::train_semaphore(uint32_t _id, uint8_t _i2c_address, uint8_t _i2c_bus, uint8_t _port) : red(train_semaphore_light_color::red), yellow(train_semaphore_light_color::yellow), green(train_semaphore_light_color::green), semaphore_id(_id), i2c_address(_i2c_address), i2c_bus(_i2c_bus), port(_port)
{
}

bool trainman::train_semaphore::set_aspect(train_semaphore_light_color _color, bool _state)
{

    switch (_color)
    {
    case train_semaphore_light_color::red:
        red.set_state(_state);
        break;
    case train_semaphore_light_color::yellow:
        yellow.set_state(_state);
        break;
    case train_semaphore_light_color::green:
        green.set_state(_state);
        break;
    default:
        return false;
    }
    return true;
}
namespace
{

    const std::string to_string(trainman::train_semaphore_light_color train_semaphore_light_color) noexcept
    {
        switch (train_semaphore_light_color)
        {
        case trainman::train_semaphore_light_color::undefined:
            return "undefined";
        case trainman::train_semaphore_light_color::red:
            return "red";
        case trainman::train_semaphore_light_color::yellow:
            return "yellow";
        case trainman::train_semaphore_light_color::green:
            return "green";
        }

        return "unknown";
    }
}

namespace trainman
{

    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light_color train_semaphore_light_color)
    {
        return os << to_string(train_semaphore_light_color);
    }

    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light_state light_state)
    {
        return os << (light_state.get_state() ? "on" : "off");
    }

    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light light)
    {
        return os << (light.get_color()) << ':' << light.get_state();
    }

    std::ostream &operator<<(std::ostream &os,
                             const trainman::train_semaphore &train_semaphore)
    {
        return os << "Semaphore " << train_semaphore.get_semaphore_id() << ": " << train_semaphore.red << "," << train_semaphore.yellow << "," << train_semaphore.green;
    }
}