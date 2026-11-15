#include <array>
#include <cstdint>
#include <cstdio>

#include "pico/stdlib.h"
#include "hardware/watchdog.h"

namespace {

constexpr unsigned heartbeat_led = PICO_DEFAULT_LED_PIN;

enum class Aspect : std::uint8_t {
    red,
    yellow,
    green
};

constexpr auto aspects = std::array{
    Aspect::red,
    Aspect::yellow,
    Aspect::green
};

constexpr const char* to_string(Aspect aspect) noexcept {
    switch (aspect) {
        case Aspect::red:    return "red";
        case Aspect::yellow: return "yellow";
        case Aspect::green:  return "green";
    }

    return "unknown";
}

} // namespace

int main() {
    stdio_init_all();

    gpio_init(heartbeat_led);
    gpio_set_dir(heartbeat_led, GPIO_OUT);

    std::printf("Railroad node starting\n");

    // Reset the MCU if the main loop stalls for 2 s.
    watchdog_enable(2000, true);

    std::uint32_t iteration = 0;
    bool led_state = false;

    while (true) {
        watchdog_update();

        led_state = !led_state;
        gpio_put(heartbeat_led, led_state);

        const auto aspect =
            aspects[iteration % aspects.size()];

        std::printf(
            "Heartbeat %lu, aspect=%s\n",
            static_cast<unsigned long>(iteration),
            to_string(aspect)
        );

        ++iteration;
        sleep_ms(500);
    }
}
