# Germinator

An air-gapped Bitcoin seed management utility built for the Raspberry Pi Pico 2 and Waveshare Pico-LCD-1.3.

> ⚠️ WARNING
>
> This software is experimental and under active development.
>
> Do not use generated seeds, recovery phrases, XOR shares, or derived backups to secure real Bitcoin funds until the code has been independently reviewed and thoroughly tested.

---

## Overview

Germinator is an experimental project aiming to provide offline Bitcoin seed generation and recovery tools on inexpensive hardware.

The project runs entirely on a Raspberry Pi Pico 2 paired with a Waveshare Pico-LCD-1.3 display and uses a menu-driven interface controlled by the onboard joystick and buttons.

The application is designed to operate offline. The UI runs in MicroPython;
the custom firmware includes a native libwally module for fingerprint derivation.

## Install

1. Download the matching Pico 2 firmware UF2 and application ZIP from a
   [release](https://github.com/Entropypp/germinator/releases). GitHub Actions
   builds, when available, provide a firmware artifact separately.
2. Hold BOOTSEL while connecting the Pico 2 by USB, then copy the UF2 to the
   drive that appears. The device will reboot.
3. Extract the application ZIP on your computer. Using Thonny, copy `main.py`
   and the `core/`, `crypto/`, `data/`, `drivers/`, `fonts/`, `screens/`, and
   `ui/` directories to the Pico, preserving their directory structure.
4. Restart the device. Install the firmware and application from the same
   release: the application requires the native `germinator_crypto` module.

For source builds, CI details and troubleshooting, see
[the native crypto guide](modules/README.md).

---

## Current Features

### Hardware Support

- Raspberry Pi Pico 2 (RP2350)
- Waveshare Pico-LCD-1.3
- ST7789 240×240 IPS display
- Hardware buttons (A/B/X/Y)
- Directional joystick
- PWM backlight control

### User Interface

- Custom screen manager
- Animated menu scrolling
- Navigation stack
- Bitmap font rendering
- 16×16 menu fonts
- 24×24 title fonts
- Full framebuffer rendering
- Screen abstraction framework

### Seed tools

- Restore 12- or 24-word English BIP39 mnemonics, check their checksum, and
  calculate a BIP32 master fingerprint. The restore screen uses an empty
  passphrase.
- List and view restored seeds in **My Seeds**. The store holds up to 10 seeds
  in memory only; a reboot or power loss clears it. Python-managed copies of
  sensitive data are not guaranteed to be erased.
- Dice entropy, coin entropy, seed XOR and BIP85 are menu placeholders, not
  implemented features. Do not rely on the app to generate secure seeds.

---

## Hardware

### Display

- Controller: ST7789VW
- Resolution: 240×240
- Interface: SPI

### GPIO Mapping

| Function | GPIO |
|----------|------|
| LCD MOSI | GP11 |
| LCD CLK | GP10 |
| LCD CS | GP9 |
| LCD DC | GP8 |
| LCD RST | GP12 |
| LCD BL | GP13 |
| Button A | GP15 |
| Button B | GP17 |
| Button X | GP19 |
| Button Y | GP21 |
| Joystick Up | GP2 |
| Joystick Down | GP18 |
| Joystick Left | GP16 |
| Joystick Right | GP20 |
| Joystick Press | GP3 |

---

## Project Structure

```text
germinator/

├── main.py
├── README.md
├── core/
├── crypto/
├── data/
├── external/libwally-core/
├── modules/
├── patches/
├── scripts/
├── drivers/
│   ├── input.py
│   └── LCD_1inch3.py
│
├── fonts/
│   ├── font16.py
│   ├── font24.py
│   ├── generated_font16.py
│   └── generated_font24.py
│
├── screens/
│   ├── menu_screen.py
│   ├── stub_screen.py
│   └── tools/
│
├── ui/
│   ├── screen.py
│   ├── screen_manager.py
│   └── ui.py
└── tests/
```

### Directory Overview

| Directory | Purpose |
|------------|---------|
| `drivers/` | Hardware-specific code including LCD and input handling |
| `fonts/` | Bitmap font renderers and generated glyph tables |
| `screens/` | User interface screens and application menus |
| `screens/tools/` | Restore and seed-management screens and feature placeholders |
| `ui/` | Core UI framework including screen abstraction and navigation |
| `crypto/` | Bitcoin-related cryptographic functions and algorithms |
| `data/` | Static data files such as BIP39 wordlists and configuration |
| `core/` | Application state and in-memory seed store |
| `external/libwally-core/` | Pinned libwally Git submodule |
| `modules/` | Native MicroPython module and build guide |
| `patches/`, `scripts/` | libwally build patch and patch application script |
| `tests/` | Host-side Python tests |