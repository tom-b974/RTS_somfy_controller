# Raspberry Pi setup (Home Assistant OS)

The Raspberry Pi hosts **Home Assistant** and the **Mosquitto** broker the
ESP32 connects to. This guide installs **Home Assistant OS**: the official
turnkey system — the Pi is fully dedicated to Home Assistant and everything
is managed from the web UI (one-click add-ons, backups, updates).

> Recommended hardware: Raspberry Pi 4 (2 GB or more) or Pi 5, a good
> 32 GB+ SD card, and preferably **Ethernet** (WiFi is possible but less
> straightforward on Home Assistant OS).

## 1. Flash the SD card

With [Raspberry Pi Imager](https://www.raspberrypi.com/software/):

1. **Choose OS** → *Other specific-purpose OS* → *Home assistants and home
   automation* → **Home Assistant** → your Pi model.
2. Flash the card, insert it, connect **Ethernet** and power.

> Note: the Imager's advanced options (SSH, WiFi, user) do not apply to
> Home Assistant OS — that's expected, everything is configured in the
> browser afterwards.

## 2. First boot

1. Wait 10–20 minutes (the Pi downloads the latest HA version).
2. Open `http://homeassistant.local:8123` (or the Pi's IP, visible in your
   router's interface).
3. Create the admin account, name the installation, set the location.

**Fixed IP recommended**: add a **DHCP reservation** in your router
(bind the Pi's MAC address to a fixed IP, e.g. `192.168.1.10`). The MQTT
broker address configured in the ESP32 will point to this IP.

## 3. Install the Mosquitto broker (add-on)

1. **Settings → Add-ons → Add-on store**.
2. Search **Mosquitto broker** → *Install*.
3. Enable "Start on boot", then *Start*.

## 4. Create the ESP32's MQTT user

The Mosquitto add-on accepts Home Assistant accounts:

1. **Settings → People → Users** tab → *Add user*.
2. Name: `somfy`, strong password. Tick "Can only log in from the local
   network".

## 5. Enable the MQTT integration

1. **Settings → Devices & Services**: the **MQTT** integration usually
   offers itself as soon as Mosquitto runs → *Configure* and confirm (it
   points to the add-on automatically).
2. Otherwise: *Add integration* → MQTT → broker `core-mosquitto`,
   port `1883`.

## 6. ESP32 side

Open the ESP32's settings page — **`http://rts-somfy.local/config`** if
its WiFi is already configured, otherwise through the `RTS-Somfy-Config`
portal — and fill in: broker = the Pi's IP (e.g. `192.168.1.10`), port
1883, user `somfy` + the password from step 4. No recompiling.
The "Somfy RTS Controller" device and its covers appear in
**Settings → Devices & Services → MQTT**
(see [HOME_ASSISTANT.md](HOME_ASSISTANT.md)).

## 7. Mobile app and remote access

The official **Home Assistant Companion** app (iOS/Android): at home,
enter `http://192.168.1.10:8123` on first launch.

To control the shutters **away from home**, two options:

- **Home Assistant Cloud (Nabu Casa)** — ~€6.50/month: zero network
  configuration, the app works everywhere, and it funds HA development
  (Settings → Home Assistant Cloud).
- **Tailscale** (free) — private VPN, nothing exposed to the Internet:
  install the **Tailscale add-on** (same store as step 3), link your
  account via the link shown in the add-on logs, install the Tailscale
  app on your phone (same account), then use the Pi's Tailscale IP
  (`100.x.y.z`) in the HA app. The app switches between internal and
  external URLs by itself if you set both.

Avoid if you're starting out: opening port 8123 on your router (direct
exposure of HA to the Internet).

## 8. Backups

**Settings → System → Backups**: schedule a weekly automatic backup. It
includes the HA configuration and add-ons (Mosquitto and its users).

## Troubleshooting

| Symptom | Lead |
|---|---|
| `homeassistant.local` not found | Use the IP directly (visible in the router); first boot is long (10–20 min) |
| ESP32: `rc=-2` | Correct Pi IP on the `/config` page? Mosquitto add-on started? |
| ESP32: `rc=4`/`rc=5` | Username/password (step 4) don't match |
| Nothing in HA | MQTT integration configured (step 5)? Search "Somfy" in Devices & Services → MQTT |
| Entities "unavailable" | ESP32 offline: check its power/WiFi (`status` over serial) |
