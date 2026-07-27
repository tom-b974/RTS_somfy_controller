# Contributing

Thanks for your interest! This project is a personal home-automation
controller, but contributions are welcome.

## Reporting an issue

Open an issue with: your hardware (board, radio module, revision), the
serial monitor logs (115200 baud) and the steps to reproduce.

## Proposing a change

1. Fork + branch from `main` (`git checkout -b my-change`).
2. The build must pass: `pio run` (CI checks every PR).
3. Style: match the existing code (Arduino C++, configuration centralised
   in `include/config.h`).
4. Documentation in **English**, in `docs/`.
5. Open the pull request explaining the why.

## Project-specific gotchas

- No hardcoded credentials: WiFi and MQTT go through the captive portal
  and NVS (namespace `netcfg`), never through the code. The only optional
  secret — the OTA password — lives in `include/secrets.h` (git-ignored,
  template in `secrets.example.h`); never commit it.
- Channel `address`/`id` values are fixed at creation (managed by
  `Channels.cpp`); never change them after pairing — that would
  desynchronise already-paired shutters (rolling codes, NVS namespace
  `somfy`).
- The web UI is bilingual (FR/EN, `UiText` struct in `WebUi.cpp`): add
  every new user-facing string to **both** languages, and never reference
  repository files in the UI (end users only have the device).
