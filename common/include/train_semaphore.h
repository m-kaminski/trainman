#pragma once
#include <cstdint>
#include <string>

namespace trainman
{

    enum class train_semaphore_light_color : std::uint8_t
    {
        undefined = 0,
        red = 1,
        yellow = 2,
        green = 3,
        max_value = 4
    };

    // looks like a wrapper for bool, but it will encompass unknown/undefined states later too
    class train_semaphore_light_state
    {
    public:
        train_semaphore_light_state(bool _s) : state(_s) {}
        train_semaphore_light_state() : state(false) {}
        void set_state(bool _state) { state = _state; }
        bool get_state() const { return state; }

    private:
        bool state;
    };

    class train_semaphore_light
    {
    public:
        train_semaphore_light(train_semaphore_light_color _color) : color(_color) {}
        train_semaphore_light_color get_color() const { return color; }
        void set_state(bool _state) { state.set_state(_state); }
        train_semaphore_light_state get_state() const { return state; }

    private:
        train_semaphore_light_state state;
        train_semaphore_light_color color;
    };

    class train_semaphore
    {
        friend std::ostream & operator<<(std::ostream &os, const trainman::train_semaphore &train_semaphore);

    private:
        train_semaphore_light red;
        train_semaphore_light yellow;
        train_semaphore_light green;
        uint32_t semaphore_id;

        uint8_t i2c_address;
        uint8_t i2c_bus;
        uint8_t port;
        
    public:
        train_semaphore();
        train_semaphore(uint32_t _id);
        train_semaphore(uint32_t _id, uint8_t _i2c_address, uint8_t _i2c_bus, uint8_t _port);

        train_semaphore_light_state get_red() const { return red.get_state(); }
        train_semaphore_light_state get_yellow() const { return yellow.get_state(); }
        train_semaphore_light_state get_green() const { return green.get_state(); }
        uint8_t get_light_count() const { return 3; } 
        uint32_t get_semaphore_id() const { return semaphore_id; }
        uint8_t get_i2c_address() const { return i2c_address; }
        uint8_t get_i2c_bus() const { return i2c_bus; }
        uint8_t get_port() const { return port; }


        bool set_aspect(train_semaphore_light_color aspect, bool state);
        void set_i2c_address(uint8_t _i2c_address) { i2c_address = _i2c_address; }
        void set_i2c_bus(uint8_t _i2c_bus) { i2c_bus = _i2c_bus; }
        void set_port(uint8_t _port) { port = _port; }
    };

    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light_color train_semaphore_light_color);
    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light_state light_state);
    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore_light light);
    std::ostream &operator<<(std::ostream &os, const trainman::train_semaphore &train_semaphore);

}
