# Pico 2 C firmware build

This is a separate C firmware build profile for validating libwally on the
RP2350. The existing MicroPython application and Waveshare LCD driver remain
unchanged; this initial target only initializes libwally and reports its build
version over USB serial.

The libwally source is pinned as a Git submodule under `external/libwally-core`.
The Pico SDK is pinned to release 2.2.0 in the GitHub Actions workflow.
The build applies a small tracked patch so libwally's CMake project uses its
own source and binary directories when included as a subproject.
That patch fixes the build integration only; it does not add RP2350-specific
crypto acceleration or an entropy provider.

## Local build

Install CMake, Ninja, `gcc-arm-none-eabi`, and `libnewlib-arm-none-eabi`, then
initialize the submodules:

```sh
git submodule update --init --recursive
git clone --branch 2.2.0 --depth 1 --recurse-submodules \
  https://github.com/raspberrypi/pico-sdk.git /path/to/pico-sdk
bash scripts/apply-libwally-patches.sh
cmake -S firmware -B build/pico2 -G Ninja \
  -DPICO_SDK_PATH=/path/to/pico-sdk -DPICO_BOARD=pico2
cmake --build build/pico2
```

The UF2 image is `build/pico2/seedmate_pico_firmware.uf2`. This is a build
smoke-test, not yet the SeedMate UI firmware: the C display/input driver port
and cryptographic entropy source still need to be implemented and validated
before the image can replace the existing MicroPython app or generate seeds.
