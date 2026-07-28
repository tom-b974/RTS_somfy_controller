# Using without Home Assistant

Home Assistant is **not required**: the controller offers four independent
control paths, from simplest to most integrated.

| Mode | Requires | For whom |
|---|---|---|
| [Serial CLI](#1-serial-cli) | A USB cable | Testing, pairing, debugging |
| [Web interface](#2-embedded-web-interface) | WiFi (captive portal) | One-tap control from any browser, zero hub |
| [HTTP API](#3-http-api) | WiFi (captive portal) | Scripts, Node-RED, Jeedom, cron… |
| [Generic MQTT](#4-generic-mqtt) | WiFi + a broker | Domoticz, OpenHAB, ioBroker… |

WiFi is configured **without recompiling**: on first boot (or via the
`config` serial command), the ESP32 starts the `RTS-Somfy-Config` network —
joining it opens the configuration page (WiFi + MQTT broker).

## 1. Serial CLI

Always available, even with no WiFi configured: serial monitor at 115200
baud, commands `1u`/`1d`/`1s`/`1p` (channel key + action), `check`,
`status`, `config`, `netreset`, `help`. See [PAIRING.md](PAIRING.md).

## 2. Embedded web interface

Once WiFi is configured (captive portal), the ESP32 serves a control page
on port 80. Open **`http://rts-somfy.local/`** — the mDNS hostname makes
the device reachable without knowing its IP (the IP is also printed at
boot and by the `status` command).

▲ ■ ▼ + "prog" (pairing) buttons for every channel — from any browser on
the local network (phones included; add the page to your home screen for
one-tap access). The **`/config`** page (⚙ button) manages channels, the
MQTT broker and the WiFi network, without any USB cable. The interface is
available in French and English.

MQTT is not required: leave the "broker" field empty to disable it
entirely.

> ⚠️ The interface has **no authentication**: local network only, never
> expose it to the Internet (no port forwarding).

## 3. HTTP API

The same actions, drivable by any HTTP client:

| Request | Effect |
|---|---|
| `POST /api/cmd?ch=volet1&a=up` | Open shutter 1 |
| `POST /api/cmd?ch=volet3&a=down` | Close shutter 3 |
| `POST /api/cmd?ch=general&a=stop` | Stop / favourite position (all) |
| `POST /api/cmd?ch=volet2&a=prog` | Pair shutter 2 |
| `GET /api/status` | Radio state + channel list (JSON) |
| `GET /api/channels/export` | Download the channel list (backup) |

Channels: the `id`s of the channels managed on the `/config` page (defaults
`volet1` … `volet4` and `general`; list visible on `/api/status`).
Actions: `up`, `down`, `stop` (or `my`), `prog`.

> If a web password is set (Settings → Security), every request — including
> the API — requires HTTP basic auth (username `admin`), e.g.
> `curl -u admin:PASSWORD ...`.

```sh
curl -X POST "http://192.168.1.42/api/cmd?ch=general&a=down"
curl http://192.168.1.42/api/status
```

Usage examples: *http request* node in Node-RED, Jeedom HTTP scenario,
cron script on a NAS, iOS/Android shortcuts…

## 4. Generic MQTT

The topics work with **any broker** (standalone Mosquitto, Domoticz,
OpenHAB, ioBroker…) — Home Assistant discovery is just an optional layer
on top:

| Topic | Direction | Payload |
|---|---|---|
| `somfy_rts/<channel-id>/set` | → ESP32 | `OPEN`, `CLOSE`, `STOP`, `MY`, `PROG` |
| `somfy_rts/availability` | ESP32 → | `online` / `offline` (retained, LWT) |

```sh
mosquitto_pub -h 192.168.1.10 -u somfy -P '...' -t somfy_rts/volet1/set -m OPEN
```

If you don't use Home Assistant, set `HA_DISCOVERY_ENABLED = false` in
`include/config.h`: the ESP32 stops publishing `homeassistant/...`
discovery messages (everything else is identical).

## And with no network at all?

As long as nothing is configured in the portal, the controller works in
serial-CLI-only mode (the portal closes after 5 minutes and the radio is
never blocked) — handy for a first radio validation before setting up the
network.
