# RTS Somfy Controller

Controls Somfy RTS roller shutters (433.42 MHz) with an ESP32-S3-WROOM and
an E07-M1101D (CC1101) module. Product-style firmware: channels, WiFi and
MQTT are all configured from the embedded web UI, nothing in code. See
docs/ROADMAP.md for status.

## Commands

```sh
pio run              # build
pio run -t upload    # flash
pio device monitor   # serial monitor (115200 baud)
```

On Windows, if `pio` is not in PATH:
`%USERPROFILE%\.platformio\penv\Scripts\platformio.exe`.
The user (Neil) builds and flashes himself from VSCode — don't run
build/upload commands unless asked.

## Architecture

- `src/main.cpp` — serial CLI (`<key><action>` per channel, `check`,
  `status`, `config`, `netreset`, `help`) and orchestration; rebuilds the
  SomfyRemote instances whenever the channel list changes. Non-blocking
  status-LED state machine (`updateLed`, priority base states + transient
  `ledFlash` events) — legend mirrored in the web guide (`UiText`).
- `src/Channels.cpp` + `include/Channels.h` — channel list in NVS
  (namespace `chancfg`), managed from the web page `/config` (add, rename,
  delete). Auto-generated addresses (MAC + never-reused slot). The
  `channelsSetOnChange` callback lets main rebuild remotes and refresh HA
  discovery.
- `src/HaMqtt.cpp` + `include/HaMqtt.h` — network: WiFi via **captive
  portal** (WiFiManager, AP `RTS-Somfy-Config`). Once credentials are
  saved, WiFi **auto-reconnects forever** (native + a 30 s `WiFi.reconnect()`
  nudge) and NEVER falls back to the portal — so an intentional nightly
  WiFi cut recovers on its own. The portal only opens when no credentials
  are saved (first setup) or on request (`config` serial command, `/config`
  web button, or a 3 s hold on the BOOT button `PIN_CONFIG_BUTTON` — the
  headless way to change WiFi after a router swap).
  **mDNS** hostname (`rts-somfy.local`, restarted
  on every reconnect) so the device is reachable without knowing its IP,
  MQTT + Home Assistant discovery (one cover per channel, LWT). WiFi+MQTT config persisted in NVS (namespace
  `netcfg`, separate from rolling codes) — no credentials in code, no
  secrets file. MQTT optional (empty broker), HA discovery optional
  (`HA_DISCOVERY_ENABLED`).
- `src/WebUi.cpp` + `include/WebUi.h` — embedded web UI + HTTP API
  (port 80, no auth: LAN only). Bilingual FR/EN (`UiText` struct, choice
  persisted in NVS namespace `ui`) with a built-in user guide — never
  reference repository files in the UI (end users only have the device).
  Stops while the WiFiManager portal is active (both use port 80).
- `src/CC1101.cpp` + `include/CC1101.h` — minimal CC1101 driver **written
  for this project**: OOK 433.42 MHz, async serial mode (the RTS frame is
  bit-banged on GDO0 while the radio is in TX). Don't replace with
  SmartRC-CC1101-Driver-Lib without a reason.
- `Somfy_Remote_Lib` (lib_deps) — RTS protocol + `NVSRollingCodeStorage`.
- `include/config.h` — pins, frequency, MQTT constants, and
  `DEFAULT_CHANNELS` (factory channels imported on the very first boot
  only).
- `hardware/` — enclosure CAD (Fusion 360): commit `.f3d` source +
  `.step` export, regenerated STLs in `hardware/print/`.

## Important constraints

- Channel `address`/`id` values are fixed at creation; never change them
  after pairing (rolling-code desync → re-pairing). A full flash erase
  (`pio run -t erase`) loses channels AND rolling codes.
  `DEFAULT_CHANNELS` only matters on first boot: editing it later has no
  effect (NVS is authoritative).
- The serial monitor uses the board's "UART" USB port; for the native USB
  port, enable the CDC build flags commented in `platformio.ini`.
- **Repository language: English** (docs, README, commits — it's published
  on GitHub). The web UI is bilingual FR/EN: add any new user-facing
  string to both `UiText` tables. Serial logs are accent-free
  French (legacy) — fine to migrate to English opportunistically.
- Neil (the user) communicates in French: answer him in French, keep the
  repo in English.
