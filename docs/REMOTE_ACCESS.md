# Remote access to Home Assistant (working on it from outside home)

Goal: manage your Home Assistant / Raspberry Pi from anywhere (office, on
the go) while the Pi and the RTS controller stay at home — tweak settings,
dashboards, automations, add-ons.

Good news: on Home Assistant OS you administer **almost everything through
the HA web UI** (dashboards, automations, add-ons, and even a full VS Code
and a terminal as add-ons). So "working on the Pi remotely" mostly comes
down to **reaching the HA web UI from outside**. Two ways.

## Option A — Home Assistant Cloud (Nabu Casa)

The official remote-access service (~€6.50/month). Zero network setup: it
gives you a secure external URL and makes the Companion app work
everywhere, and it funds HA development.

1. **Settings → Home Assistant Cloud** → sign up / log in.
2. Enable "Remote control". Done — the mobile app now works from anywhere.

Simplest option, nothing to configure on your router.

## Option B — Tailscale (free VPN)

A private VPN: your remote laptop/phone joins a private network with the
Pi. Nothing is exposed to the Internet.

1. **Settings → Add-ons → Add-on store**, search **Tailscale**, install,
   start.
2. Open the add-on logs, follow the login link to link your free Tailscale
   account.
3. Install the **Tailscale app** on your office laptop/phone (same
   account).
4. From the office, reach Home Assistant at `http://<pi-tailscale-ip>:8123`
   (the Tailscale IP is shown in the admin console / the app).

> To also reach the ESP32's own web page (`rts-somfy.local`) from outside,
> configure the Tailscale add-on as a **subnet router** advertising your
> home LAN (e.g. `advertise_routes: [192.168.1.0/24]`, then approve the
> route in the Tailscale admin console). Otherwise the VPN only reaches
> the Pi itself — which is enough to administer Home Assistant.

## Administering everything from the browser

Once you can reach the HA web UI remotely (Option A or B), install these
add-ons (Add-on store) — each opens **inside the HA interface**, no SSH
needed:

- **File editor** — quick edits to `configuration.yaml` and friends.
- **Studio Code Server** — a full VS Code in the browser, with the HA
  config folder open.
- **Advanced SSH & Web Terminal** — a shell/terminal, in the browser or
  over SSH.

So from the office you get dashboards, automations, add-on management,
YAML editing and a terminal — all in the browser.

## Direct SSH to the Pi (optional)

If you prefer a real SSH session (over the VPN):

```sh
ssh root@<pi-ip> -p 22222   # port and login depend on the SSH add-on config
```

## Note on the ESP32 firmware

Firmware updates to the ESP32 are done **over USB, at home** (no OTA). This
remote access is only about Home Assistant / the Raspberry Pi. Day-to-day
shutter control from outside goes through the Home Assistant app (Option A
or B) — no need to reach the ESP32's own web page.

## Security notes

- Never port-forward Home Assistant or the ESP32 directly on your router;
  use Nabu Casa or the VPN.
- Nabu Casa and Tailscale traffic are encrypted end to end.
