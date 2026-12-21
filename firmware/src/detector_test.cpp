
#include <array>
#include <cstdio>

#include "pico/stdlib.h"

constexpr std::array<uint, 2> sensor_pins = {
    6, 7,
};

constexpr std::array<uint, 2> sensor_numbers = {
    1, 2,
};

int main() {
    stdio_init_all();

    // Configure the four SSR6 contacts as inputs.
    for (uint pin : sensor_pins) {
        gpio_init(pin);
        gpio_set_dir(pin, GPIO_IN);

        // Internal pull-up to 3.3 V.
        // Open SSR contact = HIGH.
        // Closed SSR contact = LOW.
        gpio_pull_up(pin);
    }

    while (true) {
        for (size_t i = 0; i < sensor_pins.size(); ++i) {
            bool occupied = !gpio_get(sensor_pins[i]);

            printf(
                "Sensor %u: %s\n",
                sensor_numbers[i],
                occupied ? "OCCUPIED" : "CLEAR"
            );
        }

        sleep_ms(1000);
    }
}
