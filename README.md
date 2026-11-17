# Trainman
The Trainman Cometh

My software for running model train layout


# Checkout Code:
Clone with dependent submodules
` git clone --recurse-submodules git@github.com:m-kaminski/trainman.git `

If forget to recurse submodules, can do:
` git submodule update --init --recursive `

# Build And Run:

## For PICO:

Config command:
 ` cmake --preset pico2-debug -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_COMPILER=pico_arm_cortex_m33_gcc     -DPICO_TOOLCHAIN_PATH="$(dirname "$(dirname "$(command -v arm-none-eabi-gcc)")")" `

Build command:
 ` cmake --build --preset pico2-debug `

Flash command through Debug Link
 ` openocd -f interface/cmsis-dap.cfg -f target/rp2350.cfg -c "adapter speed 5000" -c "program build/pico2-debug/firmware/trainman_firmware.elf verify reset exit" `

Flash command with BOOTSEL
 ` picotool load -f build/pico2-debug/firmware/trainman_firmware.uf2 -vx `
 (alternatively copy file to whatever is exposed as mass storage device)

Connect to target:
` minicom -D /dev/ttyACM0 -b 115200 --metakey `
Disconnect:
` Alt+X  ` (on Linux) or `  Esc+X ` (on a Mac)


Using step debugger:

Start OpenOCD adapter in one window:
```
openocd \
    -f interface/cmsis-dap.cfg \
    -f target/rp2350.cfg \
    -c "adapter speed 5000"
```

In the other window can use GDB:
```
arm-none-eabi-gdb program build/pico2-debug/firmware/trainman_firmware.elf

target extended-remote localhost:3333

monitor reset init

load

break main

continue
```

To leave application running after disconnect:

```
monitor reset run
detach
quit
```

## For host side application:

Config command:
` cmake --preset host-debug `

Build command:
` cmake --build --preset host-debug `

Run:
` ./build/host-debug/host/trainman_host `

Invoke unit tests
` ctest --preset host-debug `


# Initial Set Up Of A Workstation For Developing

## MacOS


## Rocky Linux

