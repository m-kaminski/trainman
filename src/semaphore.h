#pragma once
#include <cstdint>
#include <sstream>

namespace trainman
{

    enum class semaphore_aspect : std::uint8_t
    {
        undefined = 0,
        red = 1,
        yellow = 2,
        green = 3,
    };

    constexpr const char *to_string(semaphore_aspect semaphore_aspect) noexcept
    {
        switch (semaphore_aspect)
        {
        case semaphore_aspect::undefined:
            return "undefined";
        case semaphore_aspect::red:
            return "red";
        case semaphore_aspect::yellow:
            return "yellow";
        case semaphore_aspect::green:
            return "green";
        }

        return "unknown";
    }

    class semaphore
    {
    private:
        bool red_on;
        bool yellow_on;
        bool green_on;

    public:
        semaphore(): red_on(false), yellow_on(false), green_on(false) {}

        bool get_red() const { return red_on; }
        bool get_yellow() const { return yellow_on; }
        bool get_green() const { return green_on; }
        bool set_aspect(semaphore_aspect aspect, bool state)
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
    };

    const std::string to_string(const semaphore &semaphore) noexcept
    {

        std::stringstream ss;
        ss << "Red:" << (semaphore.get_red() ? "ON" : "OFF") << ","
           << "Yellow:" << (semaphore.get_yellow() ? "ON" : "OFF") << ","
           << "Green:" << (semaphore.get_green() ? "ON" : "OFF");
        return ss.str();
    }

}