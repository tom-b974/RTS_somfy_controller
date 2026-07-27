# RTS Somfy Controller

> DIY controller for **Somfy RTS** roller shutters (433.42 MHz) — ESP32-S3 +
> CC1101, integrated with **Home Assistant** over MQTT.

<!-- After publishing on GitHub, replace YOUR-ACCOUNT and uncomment:
[![Build](https://github.com/YOUR-ACCOUNT/RTS_somfy_controller/actions/workflows/build.yml/badge.svg)](https://github.com/YOUR-ACCOUNT/RTS_somfy_controller/actions)
-->
[![License: MIT](https://img.shields.io/badge/license-MIT-green.svg)](LICENSE)
[![PlatformIO](https://img.shields.io/badge/PlatformIO-ESP32--S3-orange.svg)](https://platformio.org/)

The firmware emulates multiple **virtual Somfy remotes** (one per shutter,
plus optional group remotes), with rolling codes persisted in NVS — shutters
see them as genuine Somfy remotes.

## ✨ Features

- 🎛️ **Channels managed from your browser**: add, rename and delete
  shutters and group remotes on the ESP32's web page, like a finished
  product — auto-generated radio addresses, Home Assistant entities
  created and removed live, zero code changes
- 🏠 **Home Assistant**: automatic MQTT discovery (shutters appear on
  their own as `cover` entities), online/offline availability (LWT)
- 🌐 **Embedded web interface + HTTP API**: control from a browser or a
  script, no hub and no broker required — HA is optional
- 🌍 **French or English** interface, selectable in Settings (built-in
  user guide in both languages)
- 📡 **Generic MQTT**: works with Domoticz, OpenHAB, ioBroker…
  (HA discovery can be disabled)
- 🔧 **Serial CLI** for testing, pairing and diagnostics
  (`status`, continuous SPI monitoring, visible rolling codes)
- 💡 **Status LED**: green = ready, blinking orange = no WiFi, blinking
  blue = configuration mode, red = radio fault, blue flash = command
  sent, purple flash = pairing (legend built into the web guide)
- 📲 **No recompiling to configure**: WiFi and MQTT are set from your phone
  through a **captive portal** (no credentials in the code); once set, WiFi
  **auto-reconnects on its own** (survives a router reboot or an
  intentional nightly WiFi cut)
- 📴 Without any network configured, works in serial-CLI-only mode

## 🛠️ Hardware

| Component | Role | Approx. price |
|---|---|---|
| ESP32-S3-WROOM (DevKitC-1 or clone) | WiFi microcontroller | ~8 € |
| EBYTE E07-M1101D (CC1101) | 433 MHz transmitter | ~5 € |
| 433 MHz antenna (SMA) | **Required** to transmit | ~3 € |
| Dupont wires | Wiring | — |

Wiring (details and pitfalls in [docs/HARDWARE.md](docs/HARDWARE.md)):

| E07-M1101D | VCC | GND | GDO0 | CSN | SCK | MOSI | MISO |
|---|---|---|---|---|---|---|---|
| **ESP32-S3** | 3V3 | GND | GPIO4 | GPIO10 | GPIO12 | GPIO11 | GPIO13 |

## 🚀 Quick start

Prerequisites: [VSCode](https://code.visualstudio.com/) +
[PlatformIO extension](https://platformio.org/) (or PlatformIO Core).

```sh
git clone https://github.com/YOUR-ACCOUNT/RTS_somfy_controller.git
cd RTS_somfy_controller

pio run                 # build
pio run -t upload       # flash (board connected over USB)
pio device monitor      # serial monitor, 115200 baud
```

On boot the firmware checks the CC1101 link:
`[OK] CC1101 detecte (VERSION = 0x14)`.

### WiFi + MQTT setup (no code editing)

On first boot the ESP32 starts the **`RTS-Somfy-Config`** WiFi network:

1. Join it with your phone — the configuration page opens automatically
   (otherwise browse to `http://192.168.4.1/`).
2. Pick your WiFi, enter its password, and optionally fill in the MQTT
   broker (Raspberry Pi IP, username, password — leave empty to skip MQTT).
3. Confirm: the ESP32 stores everything and connects.
4. Reopen your browser at **`http://rts-somfy.local/`** — the device is
   always reachable there, no need to know the IP the router assigned.

Afterwards, everything is managed **without cable or recompiling**:

- Day-to-day access: **`http://rts-somfy.local/`** (mDNS hostname);
- MQTT broker changes → page **`http://rts-somfy.local/config`**;
- WiFi temporarily gone (router reboot, nightly cut…) → the device
  reconnects on its own when it returns, nothing to do;
- WiFi changed for good (new router/password) → **hold the device's BOOT
  button for 3 s** to reopen the config portal (no cable needed), or use
  the "Change WiFi network" button on `/config` / the `config` serial
  command.

> `*.local` (mDNS) works out of the box on iOS/macOS, Windows 10+ and
> recent Android. If your device can't resolve it, use the IP shown by the
> `status` serial command or found in your router — or set a DHCP
> reservation once.

The serial monitor stays available as a fallback: `config` (portal),
`netreset` (wipe network config — shutter pairings are kept).

### Serial commands

| Command | Action |
|---|---|
| `1u` / `1d` / `1s` | Channel 1: open / close / stop-favourite |
| `2u` … | Same for the other channels (`help` lists the mapping) |
| `1p` … | Pairing (Prog button) → [docs/PAIRING.md](docs/PAIRING.md) |
| `check` / `status` / `help` | Radio check / full status / help |
| `config` / `netreset` | WiFi-MQTT portal / wipe network config |

### Pairing a shutter (summary)

1. Press and hold **PROG** (~3 s) on the original remote → the shutter
   briefly jogs.
2. Press "prog" on the shutter's row in the web page (or `1p` in the
   CLI) → it jogs again: paired ✅

Full procedure, rolling codes and troubleshooting:
[docs/PAIRING.md](docs/PAIRING.md).

## 🧩 Adapting to your home

**Everything happens in the web interface**, like a commercial product: the
**`http://<esp32-ip>/config`** page lets you **add**, **rename** and
**delete** channels (shutters, group remotes) — the list lives in the
ESP32's flash, radio addresses are auto-generated (unique per device), and
the CLI, web page, API and Home Assistant update instantly.

After adding a channel, pair it with its shutter (PROG on the original
remote, then "prog" on the Shutters page). A "group" remote is just a
regular channel paired with several motors. Deleting a channel removes its
HA entity and its rolling code.

The `DEFAULT_CHANNELS` table in [include/config.h](include/config.h)
(4 shutters + 1 group) is only used on the **very first boot**.

## 🏠 Home Assistant

The ESP32 connects to your Mosquitto broker and publishes its configuration
via **MQTT discovery**: a "Somfy RTS Controller" device appears with one
`cover` entity per channel — not a single line of YAML.

- Raspberry Pi setup (Home Assistant OS, Mosquitto, mobile app, remote
  access): [docs/RASPBERRY.md](docs/RASPBERRY.md)
- Integration, MQTT topics, "vacation mode" automations:
  [docs/HOME_ASSISTANT.md](docs/HOME_ASSISTANT.md)
- Administer Home Assistant / the Pi from outside home (Nabu Casa or VPN):
  [docs/REMOTE_ACCESS.md](docs/REMOTE_ACCESS.md)

> ⚠️ Somfy RTS is **one-way**: the motor never reports its position.
> Entities operate in "optimistic" mode.

## 🔌 Without Home Assistant

HA is optional — four independent control paths
([docs/INTEGRATIONS.md](docs/INTEGRATIONS.md)):

- **Embedded web interface**: `http://rts-somfy.local/` — ▲ ■ ▼ buttons
  in the browser, zero hub;
- **HTTP API**: `POST /api/cmd?ch=volet1&a=up`, `GET /api/status` —
  scripts, Node-RED, Jeedom…;
- **Generic MQTT**: `somfy_rts/<channel>/set` topics with any broker
  (`HA_DISCOVERY_ENABLED = false` to silence HA discovery);
- **Serial CLI**: no network at all.

## 📦 3D-printed enclosure

Enclosure CAD (Fusion 360) in [hardware/](hardware/): `.f3d` + `.step`
sources, print-ready STLs and print settings.

## 📁 Project layout

```
├── include/
│   ├── config.h            # Pins, frequency, MQTT, factory channels
│   ├── CC1101.h            # Minimal CC1101 driver (custom)
│   ├── Channels.h          # Channel list in NVS, managed from the web UI
│   ├── HaMqtt.h            # Network: captive portal, MQTT, HA discovery
│   └── WebUi.h             # Embedded web interface + HTTP API
├── src/
│   ├── main.cpp            # Serial CLI + orchestration
│   ├── CC1101.cpp          # OOK 433.42 MHz, async serial mode
│   ├── Channels.cpp
│   ├── HaMqtt.cpp          # WiFiManager, MQTT, HA discovery, LWT
│   └── WebUi.cpp           # Web UI (bilingual FR/EN) + HTTP API
├── docs/                   # Documentation
├── hardware/               # Enclosure CAD (.f3d/.step/.stl)
└── platformio.ini
```

Notable technical choices: a purpose-built CC1101 driver (~150 lines,
documented registers — Somfy RTS only needs a fixed OOK configuration in
async serial mode, the frame being bit-banged on GDO0); RTS protocol via
[Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib).

## 🗺️ Roadmap

See [docs/ROADMAP.md](docs/ROADMAP.md) — phase 1 (radio chain) validated,
phase 2 (Home Assistant) being deployed.

## 🤝 Contributing

Issues and PRs welcome — see [CONTRIBUTING.md](CONTRIBUTING.md).
CI builds every commit and PR.

## ⚠️ Disclaimers

- Only use this project on **your own equipment**.
- Check your local radio regulations (433 MHz ISM band).
- After pairing: don't erase the flash (`pio run -t erase`), or you will
  have to pair everything again.
- Transmitting **without an antenna** can damage the radio module.

## 🙏 Acknowledgements

- [Legion2/Somfy_Remote_Lib](https://github.com/Legion2/Somfy_Remote_Lib) —
  RTS protocol and NVS rolling-code storage (Apache-2.0)
- [knolleary/PubSubClient](https://github.com/knolleary/pubsubclient) —
  MQTT client (MIT)
- [tzapu/WiFiManager](https://github.com/tzapu/WiFiManager) —
  captive portal (MIT)
- [Pushstack](https://pushstack.wordpress.com/somfy-rts-protocol/) —
  Somfy RTS protocol reverse engineering

## 📄 License

[MIT](LICENSE) — firmware, documentation and CAD files.
