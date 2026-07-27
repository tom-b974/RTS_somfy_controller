# Roadmap

## Phase 1 — Radio chain ✅

- [x] Minimal CC1101 driver (OOK 433.42 MHz, async serial mode)
- [x] Somfy RTS protocol (Somfy_Remote_Lib) + rolling codes in NVS
- [x] Serial CLI: open / close / stop / pairing
- [x] Virtual group remote (controls all shutters)
- [x] Chain validated on a real shutter (shutter 1 paired and driven,
      July 22, 2026)
- [ ] Pair shutters 2–4 + the group remote on all 4 motors

## Phase 2 — Home Assistant integration (MQTT over WiFi) 🚧

Home Assistant runs on a **Raspberry Pi**. The ESP32-S3 connects
**directly over MQTT** to the Pi's broker — see
[HOME_ASSISTANT.md](HOME_ASSISTANT.md).

- [x] WiFi via **captive portal** (no credentials in the code; WiFi and
      MQTT broker configurable from a phone; auto-reconnects on its own
      after a temporary outage, portal only for (re)configuration)
- [x] MQTT client to the Mosquitto broker (auto-reconnect, non-blocking)
- [x] **Home Assistant MQTT discovery**: one `cover` entity per channel,
      grouped under one device
- [x] Availability (LWT online/offline)
- [ ] End-to-end validation with Home Assistant on the Raspberry Pi
- [ ] Position estimated by travel time (optional — RTS is one-way, the
      motor never reports its state)

## Phase 3 — Comfort

- [x] Group commands (virtual group remote)
- [x] Embedded web interface + HTTP API (control without Home Assistant,
      see [INTEGRATIONS.md](INTEGRATIONS.md))
- [x] Generic MQTT (HA discovery can be disabled, MQTT can be disabled)
- [x] Channels managed from the web interface (add/rename/delete,
      persisted in NVS, auto-generated addresses, HA entities kept in
      sync — config.h only provides first-boot channels)
- [x] Bilingual web interface FR/EN (persisted choice, built-in user
      guide)
- [x] mDNS hostname (`rts-somfy.local`): reach the device without knowing
      its IP
- [x] Rich status LED (radio, WiFi, config mode, command/pairing events)
      with a legend in the web user guide
- [ ] CI: formatting check (clang-format) on top of the build

> Remote administration of Home Assistant / the Pi (Nabu Casa or Tailscale)
> is covered in [REMOTE_ACCESS.md](REMOTE_ACCESS.md). ESP32 firmware
> updates stay wired (USB) by choice.
