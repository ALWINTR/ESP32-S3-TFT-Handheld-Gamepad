# ESP32-S3 2.8" SPI TFT & 12-Button Handheld Gamepad

[![Platform: ESP32-S3](https://img.shields.io/badge/Platform-ESP32--S3-E7352C?style=flat-square&logo=espressif&logoColor=white)](https://github.com/ALWINTR/ESP32-S3-TFT-Handheld-Gamepad)
[![License: MIT](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

PlatformIO firmware for **ESP32-S3** integrating a **2.8-inch ILI9341 SPI TFT display**, shared SPI **SD card slot**, and a **12-button tactile controller** (`UP`, `DOWN`, `LEFT`, `RIGHT`, `A`, `B`, `X`, `Y`, `SELECT`, `START`, `L1`, `R1`) with real-time on-screen visual feedback.

## Hardware Pinout

| Peripheral | GPIO Mapping |
| :--- | :--- |
| **ILI9341 SPI Display** | `CS=10`, `DC=9`, `MOSI=11`, `SCLK=12`, `MISO=13`, `RST=3.3V/EN` |
| **SD Card Reader** | `CS=15` (Shared SPI bus `11/12/13`) |
| **D-Pad (`UP/DOWN/LEFT/RIGHT`)** | `6` / `7` / `38` / `14` (`INPUT_PULLUP`) |
| **Action (`A/B/X/Y`)** | `8` / `5` / `16` / `17` (`INPUT_PULLUP`) |
| **Menu & Triggers (`SELECT/START/L1/R1`)** | `18` / `21` / `47` / `42` (`INPUT_PULLUP`) |

## Build

```bash
pio run -t upload
```
