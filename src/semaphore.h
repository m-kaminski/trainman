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
        bool set_aspect(semaphore_aspect aspect, bool state);
    };


}

    constexpr const char *to_string(trainman::semaphore_aspect semaphore_aspect) noexcept;
    const std::string to_string(const trainman::semaphore &semaphore) noexcept;