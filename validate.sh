set -euo pipefail

echo "Building and testing native code"
cmake --preset host-debug
cmake --build --preset host-debug
ctest --preset host-debug

echo "Building and testing target code"
cmake --preset pico2-debug -DPICO_SDK_PATH="$PICO_SDK_PATH" -DPICO_COMPILER=pico_arm_cortex_m33_gcc     -DPICO_TOOLCHAIN_PATH="$(dirname "$(dirname "$(command -v arm-none-eabi-gcc)")")"
cmake --build --preset pico2-debug

echo "All validation done"
