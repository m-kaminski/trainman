
#include "semaphore.h"
#include <sstream>

//// : red_on(false), yellow_on(false), green_on(false) {}
trainman::semaphore::semaphore() : red(semaphore_light_color::red), yellow(semaphore_light_color::yellow), green(semaphore_light_color::green)
{
}

bool trainman::semaphore::set_aspect(semaphore_light_color _color, bool _state)
{

    switch (_color)
    {
    case semaphore_light_color::red:
        red.set_state(_state);
        break;
    case semaphore_light_color::yellow:
        yellow.set_state(_state);
        break;
    case semaphore_light_color::green:
        green.set_state(_state);
        break;
    default:
        return false;
    }
    return true;
}
namespace {

const std::string to_string(trainman::semaphore_light_color semaphore_light_color) noexcept
{
    switch (semaphore_light_color)
    {
    case trainman::semaphore_light_color::undefined:
        return "undefined";
    case trainman::semaphore_light_color::red:
        return "red";
    case trainman::semaphore_light_color::yellow:
        return "yellow";
    case trainman::semaphore_light_color::green:
        return "green";
    }

    return "unknown";
}
}

namespace trainman {

std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light_color semaphore_light_color)
{
    return os << to_string(semaphore_light_color);
}

std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light_state light_state)
{
    return os << (light_state.get_state() ? "on" : "off");
}

std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light light)
{
    return os << (light.get_color()) << ':' << light.get_state();
}

std::ostream &operator<<(std::ostream &os,
                         const trainman::semaphore &semaphore)
{
    return os << semaphore.red << "," << semaphore.yellow << "," << semaphore.green;
/*
    return os << "OSO Red:" << (semaphore.get_red() ? "ON" : "OFF") << ","
              << "Yellow:" << (semaphore.get_yellow() ? "ON" : "OFF") << ","
              << "Green:" << (semaphore.get_green() ? "ON" : "OFF");
              */
}
}