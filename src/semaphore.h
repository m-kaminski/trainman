#pragma once
#include <cstdint>
#include <string>

namespace trainman
{

    enum class semaphore_light_color : std::uint8_t
    {
        undefined = 0,
        red = 1,
        yellow = 2,
        green = 3,
    };

    // looks like a wrapper for bool, but it will encompass unknown/undefined states later too
    class semaphore_light_state
    {
    public:
        semaphore_light_state() : state(false) {}
        void set_state(bool _state) { state = _state; }
        bool get_state() const { return state; }

    private:
        bool state;
    };

    class semaphore_light
    {
    public:
        semaphore_light(semaphore_light_color _color) : color(_color) {}
        semaphore_light_color get_color() const { return color; }
        void set_state(bool _state) { state.set_state(_state); }
        semaphore_light_state get_state() const { return state; }

    private:
        semaphore_light_state state;
        semaphore_light_color color;
    };

    class semaphore
    {
        friend std::ostream & operator<<(std::ostream &os, const trainman::semaphore &semaphore);

    private:
        semaphore_light red;
        semaphore_light yellow;
        semaphore_light green;

    public:
        semaphore();

        semaphore_light_state get_red() const { return red.get_state(); }
        semaphore_light_state get_yellow() const { return yellow.get_state(); }
        semaphore_light_state get_green() const { return green.get_state(); }
        bool set_aspect(semaphore_light_color aspect, bool state);
    };

    std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light_color semaphore_light_color);
    std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light_state light_state);
    std::ostream &operator<<(std::ostream &os, const trainman::semaphore_light light);
    std::ostream &operator<<(std::ostream &os, const trainman::semaphore &semaphore);

}
