
#include <cstdio>
#include <memory>
#include "pico/stdlib.h"
#include "hardware/i2c.h"

#include "ssd1306.h"

constexpr uint SDA_PIN = 2;
constexpr uint SCL_PIN = 3;

int main()
{
    stdio_init_all();

    // Initialize I2C1 at 100 kHz.
    i2c_init(i2c1, 100'000);

    gpio_set_function(SDA_PIN, GPIO_FUNC_I2C);
    gpio_set_function(SCL_PIN, GPIO_FUNC_I2C);

    // Weak internal pull-ups.
    // External/onboard pull-ups still recommended.
    gpio_pull_up(SDA_PIN);
    gpio_pull_up(SCL_PIN);

    sleep_ms(5000);
    std::shared_ptr<trainman::display> display(new ssd1306(i2c1, 0x3C));

    if (!display->init())
    {
        printf("SSD1306 initialization failed\n");

        while (true)
        {
            sleep_ms(1000);
        }
    }

    printf("SSD1306 initialized\n");

    unsigned int seconds = 0;

    while (true)
    {
        display->clear();

        display->text(0, 0, "TRAINMAN V0.1");
        display->hline(0, 8, 128);

        display->text(0, 11, "SYSTEM: READY");

        char buffer[32];

        std::snprintf(
            buffer,
            sizeof(buffer),
            "UPTIME: %u S",
            seconds);

        display->text(0, 22, buffer);

        if (!display->show())
        {
            printf("SSD1306 update failed\n");
        }

        ++seconds;
        sleep_ms(1000);
    }
}
