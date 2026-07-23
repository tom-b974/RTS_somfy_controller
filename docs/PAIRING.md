# Pairing Somfy RTS shutters

Each channel is a **virtual remote** (24-bit address + rolling code)
managed on the device's `/config` web page. Each channel must be paired
with its shutter **once**, exactly like adding a physical Somfy remote.

## Prerequisites

- Firmware flashed; web interface reachable (or serial monitor open).
- Radio check OK (`[OK]` on boot, or `check` command — LED green).
- The shutter's **original remote** at hand.
- Stand within a few metres of the shutter.

## Procedure (repeat per shutter)

1. With the shutter's **original remote**: **long-press** (~3 s) the
   **PROG** button on the back until the shutter does a brief
   **up-and-down jog**. The motor is now in programming mode (~2 min).
2. Press **"prog"** on the channel's row in the web page (or `<key>p` in
   the CLI, e.g. `1p`).
3. The shutter jogs again: pairing confirmed.
4. Test: open / close / stop from the web page (or `1u`, `1d`, `1s`).

For a **group channel** (one channel controlling several shutters), repeat
the procedure on **each** motor with the same channel.

## Important notes

- **One shutter at a time**: programming mode should only be active on the
  target motor, otherwise several shutters may learn the remote.
- Rolling codes are stored in **NVS** (dedicated flash partition).
  Reflashing the firmware does **not** erase them.
- A **full flash erase** (`pio run -t erase`) or deleting a channel
  desynchronises the virtual remote → pair again (same procedure).
- To **remove** a virtual remote from a motor: same procedure as adding
  (PROG on an already-paired remote, then "prog") — the motor removes a
  known remote instead of adding it.

## Understanding the rolling code

Each frame carries the remote's address (fixed) and a **counter** that
increments on every transmission. When pairing, the motor memorises the
address and the current counter value; afterwards it only accepts codes
**ahead** of the one it knows (window ≈ 100) — replay protection.

- **Before pairing**: send as many test frames as you like, even out of
  range — no risk, the motor learns the current counter when pairing.
- **After pairing**: avoid hundreds of transmissions out of the shutter's
  range (beyond the ~100 window the motor ignores the remote → pair
  again).

## Reading the logs

Every transmission logs the address and **rolling code** used, and the
`status` command summarises everything (radio + all channels). Two things
to watch:

- the rolling code must **increment on every send** (`1u` twice → codes N
  then N+1) — otherwise NVS writes are failing;
- it must **survive a reboot** (note the value via `status`, press RST,
  check again) — if it resets, nothing is persisted and the shutter will
  desynchronise.

An `[ATTENTION] CC1101 muet...` message before a send means the frame most
likely never left (SPI wiring to fix).

## Troubleshooting

| Symptom | Lead |
|---|---|
| No reaction to "prog" | Antenna attached? Distance < 5 m? PROG window still open (~2 min)? |
| Works every other day | Rolling code desynchronised: pair the shutter again |
| Radio check fails | SPI wiring issue, see [HARDWARE.md](HARDWARE.md) |
| Paired but very short range | Wrong antenna (needs 433 MHz) or unstable power supply |
