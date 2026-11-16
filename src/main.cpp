#include <array>
#include <cstdint>
#include <cstdio>

#include "pico/stdlib.h"
#include "hardware/watchdog.h"
#include "ethernet.h"

extern "C" {
#include "wizchip_conf.h"
#include "w5500.h"
#include "socket.h"
#include "dhcp.h"
}


// --------------------------------------------------
// Application entry point
// --------------------------------------------------

int main()
{
    stdio_init_all();

    sleep_ms(3000);

    std::printf(
        "\nTrainman C++ W5500 DHCP/UDP test\n"
    );

    // Static storage keeps the network buffers
    // out of the main stack.
    static EthernetTest ethernet;
    // Reset the MCU if the main loop stalls for 2 s.
    watchdog_enable(2000, true);
    std::uint32_t iteration = 0;

    if (!ethernet.initialize()) {
        std::printf("Ethernet initialization failed\n");

        while (true) {
            sleep_ms(1000);
        }
    }

    while (true) {
        watchdog_update();

        ethernet.poll();

        // Other Trainman subsystems could be
        // serviced here:
        //
        // trainDetector.poll();
        // signals.poll();
        // crossing.poll();
        // display.poll();

	if (! (iteration % 1000)) {
        std::printf(
            "Heartbeat %lu\n",
            static_cast<unsigned long>(iteration)
        );
	}

        ++iteration;
        sleep_ms(1);
    }
}
