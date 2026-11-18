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
  ```
 cmake \
    --preset pico2-debug \
    -DPICO_SDK_PATH="$PICO_SDK_PATH" \
    -DPICO_COMPILER=pico_arm_cortex_m33_gcc \
    -DPICO_TOOLCHAIN_PATH="$(dirname "$(dirname "$(command -v arm-none-eabi-gcc)")")" 
 ```

Build command:
 ` cmake --build --preset pico2-debug `

Flash command through Debug Link
 ```
   openocd \
       -f interface/cmsis-dap.cfg \
       -f target/rp2350.cfg \
       -c "adapter speed 5000" \
       -c "program build/pico2-debug/firmware/trainman_firmware.elf verify reset exit" 
 ```

Flash command with BOOTSEL
 ```
  picotool load -f build/pico2-debug/firmware/trainman_firmware.uf2 -vx 
 ```
 (alternatively copy file to whatever is exposed as mass storage device)

Connect to target: ` minicom -D /dev/ttyACM0 -b 115200 --metakey `

Disconnect: `  Alt+X  ` (on Linux) or `  Esc+X ` (on a Mac)


### Using step debugger:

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
```
  cmake --preset host-debug 
```

Build command:
```
 cmake --build --preset host-debug 
```

Run CLI:
```
 ./build/host-debug/host/cli/trainman_cli x.x.x.x add_semaphore 101
 ./build/host-debug/host/cli/trainman_cli x.x.x.x set_semaphore 101 yellow on
```


Run Orchestrator:
```
 ./build/host-debug/host/orchestrator/trainman_orchestrator x.x.x.x
```

Invoke unit tests
```
 ctest --preset host-debug
```


# Initial Set Up Of A Workstation For Developing

## MacOS

```
xcode-select --install
brew install cmake ninja git python libusb openocd
brew install --cask gcc-arm-embedded

#verify installation
cmake --version
ninja --version

arm-none-eabi-gcc --version
arm-none-eabi-g++ --version
arm-none-eabi-gdb --version

openocd --version

#install Pico SDK

mkdir -p ~/development/pico
cd ~/development/pico

git clone --recurse-submodules \
    https://github.com/raspberrypi/pico-sdk.git

# Set the SDK location in your environment:
echo 'export PICO_SDK_PATH="$HOME/development/pico/pico-sdk"' \
    >> ~/.zshrc

source ~/.zshrc
# Verify:
echo "$PICO_SDK_PATH"
ls "$PICO_SDK_PATH"

# select stable release
cd "$PICO_SDK_PATH"

git tag --sort=-version:refname | head
git checkout <release-tag>
git submodule update --init --recursive

# install picotool

cd ~/development/pico

git clone https://github.com/raspberrypi/picotool.git

cd picotool

cmake -S . -B build -G Ninja
cmake --build build
sudo cmake --install build

```

## Rocky Linux

```

# 2.1 Install native development dependencies
sudo dnf groupinstall "Development Tools"

sudo dnf install \
    git \
    cmake \
    ninja-build \
    python3 \
    libusb1-devel \
    pkgconf-pkg-config \
    wget \
    tar \
    xz
sudo dnf install epel-release
sudo dnf install jimtcl jimtcl-devel pkgconf-pkg-config

sudo dnf install epel-release

sudo dnf config-manager --set-enabled crb

# 2.2 Install the Arm GNU toolchain
mkdir -p ~/development/toolchains

tar -xf ~/Downloads/arm-gnu-toolchain-*-x86_64-arm-none-eabi.tar.xz \
    -C ~/development/toolchains

cd ~/development/toolchains

ln -s "$(find "$PWD" -maxdepth 1 -type d \
    -name 'arm-gnu-toolchain-*' | head -n 1)" \
    arm-gnu

echo 'export PATH="$HOME/development/toolchains/arm-gnu/bin:$PATH"' \
    >> ~/.bashrc

source ~/.bashrc

# 2.3 Install the SDK
mkdir -p ~/development/pico
cd ~/development/pico

git clone --recurse-submodules \
    https://github.com/raspberrypi/pico-sdk.git

echo 'export PICO_SDK_PATH="$HOME/development/pico/pico-sdk"' \
    >> ~/.bashrc

source ~/.bashrc


cd "$PICO_SDK_PATH"

git checkout 2.3.1
git submodule update --init --recursive

# 2.4 Install Picotool
cd ~/development/pico

git clone https://github.com/raspberrypi/picotool.git

cd picotool

cmake -S . -B build -G Ninja
cmake --build build
sudo cmake --install build

sudo cp udev/*.rules /etc/udev/rules.d/

sudo udevadm control --reload-rules
sudo udevadm trigger

# 2.5 Install OpenOCD


sudo dnf install \
    autoconf \
    automake \
    libtool \
    make \
    texinfo \
    hidapi-devel \
    libusb1-devel

cd ~/development/pico

git clone --recurse-submodules \
    https://github.com/raspberrypi/openocd.git

cd openocd

./bootstrap

./configure \
    --enable-cmsis-dap

make -j"$(nproc)"

sudo make install

sudo cp contrib/60-openocd.rules \
    /etc/udev/rules.d/

sudo udevadm control --reload-rules
sudo udevadm trigger


# Serial permissions in udev
edit /etc/udev/rules.d/99-serial-permissions.rules

SUBSYSTEM=="tty", ATTRS{idVendor}=="2e8a", ATTRS{idProduct}=="000c", MODE="0660", GROUP="tty"


sudo udevadm control --reload-rules && sudo udevadm trigger

sudo usermod -aG tty $USER

```

