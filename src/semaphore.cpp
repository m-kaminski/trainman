
#include "semaphore.h"

constexpr const char *to_string(trainman::semaphore_aspect semaphore_aspect) noexcept
{
    switch (semaphore_aspect)
    {
    case trainman::semaphore_aspect::undefined:
        return "undefined";
    case trainman::semaphore_aspect::red:
        return "red";
    case trainman::semaphore_aspect::yellow:
        return "yellow";
    case trainman::semaphore_aspect::green:
        return "green";
    }

    return "unknown";
}

const std::string to_string(const trainman::semaphore &semaphore) noexcept
{

    std::stringstream ss;
    ss << "Red:" << (semaphore.get_red() ? "ON" : "OFF") << ","
       << "Yellow:" << (semaphore.get_yellow() ? "ON" : "OFF") << ","
       << "Green:" << (semaphore.get_green() ? "ON" : "OFF");
    return ss.str();
}

bool trainman::semaphore::set_aspect(semaphore_aspect aspect, bool state)
{

    switch (aspect)
    {
    case semaphore_aspect::red:
        red_on = state;
        break;
    case semaphore_aspect::yellow:
        yellow_on = state;
        break;
    case semaphore_aspect::green:
        green_on = state;
        break;
    default:
        return false;
    }
    return true;
}