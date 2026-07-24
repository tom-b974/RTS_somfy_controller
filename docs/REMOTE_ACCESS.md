# Remote access (working on the project from outside home)

Goal: from anywhere (office, on the go), reach the devices that stay at
home — Home Assistant, the ESP32's web interface, an SSH shell — and even
**reflash the firmware over the air**.

The web interface has no authentication, so it must **never** be exposed
directly on the Internet (no port forwarding). The clean way is a **VPN**
that makes your remote laptop/phone part of the home network. Then
`http://rts-somfy.local/`, `http://<pi-ip>:8123`, SSH and OTA all work
exactly as if you were home.

## Recommended: Tailscale on the Raspberry Pi (subnet router)

The always-on Raspberry Pi is the ideal VPN gateway. Because the ESP32
can't run a VPN client itself, we make the Pi advertise the **whole home
subnet** so every device on the LAN becomes reachable.

1. In Home Assistant: **Settings → Add-ons → Add-on store**, search
   **Tailscale**, install it, start it.
2. Open the add-on logs, follow the login link to connect it to your (free)
   Tailscale account.
3. In the add-on **Configuration**, advertise your home subnet, e.g.:

   ```yaml
   # find your subnet with the router (often 192.168.1.0/24)
   advertise_routes:
     - 192.168.1.0/24
   ```

   Restart the add-on. In the [Tailscale admin console](https://login.tailscale.com/admin/machines),
   approve the advertised route for that machine (⋯ → Edit route settings).
4. Install the **Tailscale app** on your office laptop/phone (same
   account), and enable "Use subnet routes" if asked.

From the office you can now reach:

- Home Assistant: `http://<pi-ip>:8123` (or the Companion app);
- ESP32 web UI: `http://rts-somfy.local/` (or its IP — mDNS may need the
  IP over some VPNs);
- SSH to the Pi (see below);
- OTA firmware flashing (see below).

## Alternative: your Internet router's VPN

Many ISP routers include a **WireGuard/OpenVPN** server. Enabling it and
installing the matching app on your laptop gives the same result (the whole
LAN becomes reachable) with no extra device. Consult your router's manual.

## SSH access to the Pi (optional)

On Home Assistant OS, add the **Advanced SSH & Web Terminal** community
add-on (Add-on store), set a password or authorized key in its config,
start it. Then from the office (over the VPN):

```sh
ssh root@<pi-ip> -p 22222   # port depends on the add-on config
```

## Over-the-air firmware flashing (OTA)

The firmware exposes an OTA update service, so you can push new firmware
without the USB cable — as long as you are on the LAN (directly or via the
VPN above).

```sh
# from your project folder, over Wi-Fi instead of USB:
pio run -e ota -t upload
```

The `ota` environment (in `platformio.ini`) targets `rts-somfy.local` and
authenticates with the OTA password. Make sure:

- `upload_flags = --auth=...` in `platformio.ini` matches `OTA_PASSWORD`
  in `include/config.h` (**change both** from the public default before
  publishing);
- if `rts-somfy.local` doesn't resolve over your VPN, replace
  `upload_port` with the device's IP.

Serial monitoring stays USB-only, but for logs over the network you can
watch MQTT or simply rely on the web UI. First flash of the OTA-capable
firmware still has to be done once over USB.

### Workflow from the office

1. Edit the code on your laptop (the git repo is self-contained; clone it
   anywhere).
2. `pio run` to build, `pio run -e ota -t upload` to flash the device at
   home over the VPN.
3. Check the result on `http://rts-somfy.local/` or in Home Assistant.

## Security notes

- Never port-forward the ESP32 or Home Assistant directly; always go
  through the VPN.
- Change `OTA_PASSWORD` (and the matching `--auth` flag) from the public
  default.
- Tailscale traffic is end-to-end encrypted; nothing is exposed publicly.
