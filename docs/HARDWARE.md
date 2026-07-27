# Wiring — E07-M1101D ↔ ESP32-S3-WROOM

## Overview

The EBYTE **E07-M1101D** module embeds a TI **CC1101** transceiver driven
over SPI. The firmware only uses SPI to configure the radio; the Somfy RTS
frame itself is bit-banged on the **GDO0** pin while the radio transmits
(CC1101 asynchronous serial mode).

## Wiring table

Valid for an **ESP32-S3-DevKitC-1**-style board (WROOM module) and an
**E07-M1101D V2.0** (official EBYTE pin numbering below). All ESP32-side
pins are configurable in [include/config.h](../include/config.h).

| Module pin (V2.0) | Name | ESP32-S3 | Role |
|---|---|---|---|
| 1 | GND | GND | Ground |
| 2 | VCC | 3V3 | Power — **3.3 V only** (1.8–3.6 V) |
| 3 | GDO0 | GPIO4 | TX data (bit-banged RTS protocol) |
| 4 | CSN (CSB) | GPIO10 | SPI chip select |
| 5 | SCK | GPIO12 | SPI clock |
| 6 | MOSI (SI) | GPIO11 | MCU → CC1101 data |
| 7 | MISO (SO/GDO1) | GPIO13 | CC1101 → MCU data |
| 8 | GDO2 | — | Not connected |

> ⚠️ **Mind the module revision**: the E07-M1101D V2.0 does **not** have
> the same pin order as V1 (a classic source of hard-to-debug wiring
> mistakes). The table above follows the current EBYTE manual (V2.0) — in
> any case, **trust the silkscreen** on your module, not the expected pin
> positions. Labels may read `SI`/`SO` instead of `MOSI`/`MISO`. Firmware
> side, nothing changes between V1 and V2: same CC1101.

## Things to watch

- **3.3 V only**: the CC1101 is not 5 V tolerant. The ESP32-S3 uses 3.3 V
  logic, no level shifter needed.
- **Antenna required** before transmitting (433 MHz antenna on the SMA
  connector): transmitting without one can damage the output stage, and
  range would be near zero anyway.
- Keep SPI wires **short** (< 15 cm) and firmly seated. Typical symptom of
  marginal wiring: the `VERSION` register changes between reads
  (e.g. 0x1E then 0x1B) — a healthy chip always returns the same value.
- Avoid moving the wiring to ESP32-S3 *strapping* pins (GPIO0, GPIO3,
  GPIO45, GPIO46) or to flash/PSRAM pins (GPIO26–37 depending on module).
- The board's 3V3 pin easily supplies the ~30 mA the module draws when
  transmitting at +10 dBm.

## Somfy RTS frequency

Somfy RTS transmits at **433.42 MHz**, not 433.92 MHz (the usual 433 MHz
module frequency). This is set in `config.h` and applied to the CC1101
`FREQ` register by the custom driver ([src/CC1101.cpp](../src/CC1101.cpp)).

## Flashing and serial monitor

- `pio run -t upload` with the board connected over USB.
- Most DevKitC boards have **two USB ports**: use the **"UART"/"COM"**
  port (onboard USB-serial bridge). To use the **"USB"** port (native S3
  USB), uncomment the `ARDUINO_USB_CDC_ON_BOOT` build flags in
  [platformio.ini](../platformio.ini).
- If the upload won't start: hold **BOOT**, tap **RST**, release BOOT,
  then retry.

## Verification

On boot the firmware reads the CC1101 `VERSION` register:

- `[OK] CC1101 detecte (VERSION = 0x14)` → SPI wiring good (0x14 = genuine
  CC1101; some clones return other non-zero values).
- `[ERREUR] CC1101 introuvable` → check VCC/GND, SCK/MISO/MOSI/CSN.

The `check` serial command re-runs this test on demand, and the status LED
tracks the SPI link in real time (green/red) — handy for wiggle-testing
wires one by one.

## Configuration button

The board's **BOOT** button (GPIO0) doubles as the config button: **hold it
3 s** during normal operation to reopen the WiFi portal
(`RTS-Somfy-Config`) — the way to change WiFi after switching your router,
with no cable. Configurable via `PIN_CONFIG_BUTTON` in `config.h` (set to
`-1` to disable, or another GPIO if you wire a dedicated button).
