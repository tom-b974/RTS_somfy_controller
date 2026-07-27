# Home Assistant integration (MQTT)

The ESP32 connects over WiFi to Home Assistant's MQTT broker and publishes
its configuration via **MQTT discovery**: shutters appear automatically,
nothing to write in `configuration.yaml`.

## Prerequisites (Home Assistant side)

Set up Home Assistant, the Mosquitto broker add-on and an MQTT user by
following the [official Home Assistant documentation](https://www.home-assistant.io/).
In short, you need:

1. Home Assistant up and running;
2. a **Mosquitto** broker listening on port 1883 (add-on);
3. HA's **MQTT** integration configured against that broker;
4. an MQTT user for the ESP32 (e.g. `somfy`).

## Firmware configuration

Everything happens **from your phone**, no code and no cable:

- **First boot** (WiFi not yet configured): the ESP32 starts the
  **`RTS-Somfy-Config`** WiFi network — join it, the configuration page
  opens (otherwise `http://192.168.4.1/`): pick your WiFi and fill in the
  MQTT broker (Raspberry IP, port 1883, username/password).
- **WiFi already configured** (broker added later): simply open
  **`http://rts-somfy.local/config`** and fill in the MQTT fields —
  applied immediately, no reboot.

Then check the serial monitor (optional):

```text
[WiFi] Connecte a MyNetwork, IP 192.168.1.42
[MQTT] Connexion au broker 192.168.1.10:1883...
[MQTT] Decouverte Home Assistant publiee (5 covers).
[MQTT] Connecte, en attente de commandes.
```

The `status` command also reports WiFi/MQTT state at any time.

> WiFi temporarily down (router reboot, nightly cut)? The device
> reconnects on its own when it comes back — nothing to do. Changed router
> or password for good? Use the "Change WiFi network" button on `/config`
> or the `config` serial command. `netreset` wipes the whole network
> configuration (shutter pairings are kept).

## What appears in Home Assistant

A **"Somfy RTS Controller"** device (Settings → Devices & Services → MQTT)
with one `cover` entity per channel — by default **Volet 1** to **Volet 4**
and **Volets (general)** (the group remote). Open / stop / close buttons.
Add/rename/delete channels on the ESP32's `/config` page: HA entities
follow immediately.

> **No real position**: Somfy RTS is one-way, the motor never reports its
> state. Covers run in "optimistic" mode: HA assumes the command
> succeeded. The ESP32's availability (online/offline) is reliable though
> (MQTT LWT).

## MQTT topics

| Topic | Direction | Content |
|---|---|---|
| `somfy_rts/volet1/set` … | HA → ESP32 | `OPEN`, `CLOSE`, `STOP` (also `MY`, `PROG`) |
| `somfy_rts/general/set` | HA → ESP32 | Same, for all shutters |
| `somfy_rts/availability` | ESP32 → HA | `online` / `offline` (retained, LWT) |
| `homeassistant/cover/somfy_rts/<channel>/config` | ESP32 → HA | Discovery (retained) |

The `PROG` payload even allows pairing from HA (Developer tools → MQTT) or
from the command line, without touching the USB cable:

```sh
mosquitto_pub -h 192.168.1.10 -u somfy -P '...' -t somfy_rts/volet1/set -m OPEN
```

## Automation examples (vacation mode)

Everything is done in the UI (Settings → Automations & Scenes), no YAML.
The YAML equivalents below are for reference — adapt entity IDs to yours
(visible in Settings → Devices & Services → Entities,
e.g. `cover.volets_general`).

**1. The "Vacation mode" switch** — Settings → Devices & Services →
*Helpers* tab → *Create helper* → **Toggle**, name it "Vacation mode".
It shows up in the app: switch it on when leaving.

**2. Close every shutter at 9 pm while away:**

```yaml
alias: "Vacation: evening close"
triggers:
  - trigger: time
    at: "21:00:00"
conditions:
  - condition: state
    entity_id: input_boolean.vacation_mode
    state: "on"
actions:
  # random 0-30 min delay: more believable presence simulation
  - delay:
      minutes: "{{ range(0, 30) | random }}"
  - action: cover.close_cover
    target:
      entity_id: cover.volets_general
```

**3. Open everything at 8 am:** same with `at: "08:00:00"` and
`cover.open_cover`.

**No-switch variant**: the Companion app handles geolocation — replace the
condition with "nobody home" (`condition: state`, `entity_id: zone.home`,
`state: "0"`) so closing/opening arms itself as soon as everyone has left.

## Troubleshooting

| Symptom | Lead |
|---|---|
| `[MQTT] Echec (rc=-2)` | Broker unreachable: IP/port, ESP32 and Pi on the same network? |
| `[MQTT] Echec (rc=4)` or `(rc=5)` | Credentials refused / not authorised: MQTT username/password |
| Nothing in HA | MQTT integration active? Search "Somfy" in Devices & Services → MQTT |
| `MQTT : desactive (aucun broker configure)` | Set the broker on the `/config` page |
| Entities "unavailable" in HA | ESP32 offline: check power/WiFi (`status` over serial) |
