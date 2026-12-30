#include "pico/stdlib.h"

constexpr uint turnout_in1_pin = 12;
constexpr uint turnout_in2_pin = 13;

constexpr uint32_t turnout_pulse_ms = 50;

enum class turnout_position {
    straight,
    diverging
};

void turnout_init()
{
    gpio_init(turnout_in1_pin);
    gpio_init(turnout_in2_pin);

    gpio_put(turnout_in1_pin, false);
    gpio_put(turnout_in2_pin, false);

    gpio_set_dir(turnout_in1_pin, GPIO_OUT);
    gpio_set_dir(turnout_in2_pin, GPIO_OUT);
}

void turnout_idle()
{
    gpio_put(turnout_in1_pin, false);
    gpio_put(turnout_in2_pin, false);
}

void turnout_set_position(turnout_position position)
{
    turnout_idle();

    switch (position) {
        case turnout_position::straight:
            gpio_put(turnout_in1_pin, true);
            break;

        case turnout_position::diverging:
            gpio_put(turnout_in2_pin, true);
            break;
    }

    sleep_ms(turnout_pulse_ms);

    // Remove power from the solenoid.
    turnout_idle();
}

int main()
{
    turnout_init();

    sleep_ms(1000);

    turnout_set_position(turnout_position::straight);

    sleep_ms(1000);

    turnout_set_position(turnout_position::diverging);

    sleep_ms(1000);

    turnout_set_position(turnout_position::straight);

    sleep_ms(1000);

    turnout_set_position(turnout_position::diverging);
    return 0;
}