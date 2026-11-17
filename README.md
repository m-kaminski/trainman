# trainman
The Trainman Cometh


For PICO:

Config command:
 cmake --preset pico2-debug     -DPICO_SDK_PATH="$PICO_SDK_PATH"     -DPICO_COMPILER=pico_arm_cortex_m33_gcc     -DPICO_TOOLCHAIN_PATH="$(dirname "$(dirname "$(command -v arm-none-eabi-gcc)")")"

Build command:
 cmake --build --preset pico2-debug

Flash command
 openocd     -f interface/cmsis-dap.cfg     -f target/rp2350.cfg     -c "adapter speed 5000"     -c "program build/pico2-debug/firmware/trainman.elf  verify reset exit"

