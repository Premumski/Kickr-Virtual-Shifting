# Modifications in this fork

This repository is a modified version of
[Berg0162/Kickr-Virtual-Shifting](https://github.com/Berg0162/Kickr-Virtual-Shifting) by J. van den Berg,
licensed under the GNU General Public License v3.0. The modifications are licensed under GPL-3.0 as well.

Modified by Premumski, 2026-12-06. Every changed source file carries a notice at its top.

## Summary of changes

1. **Virtual Shifting via Wahoo wheel circumference** (`VS_WHEEL_CIRCUMFERENCE_METHOD`, on by default)
   - On every shift the KICKR gets a different wheel circumference (Wahoo opcode `0x48`):
     `circumference' = WHEEL_CIRCUMFERENCE_MM * zwiftGearRatio / (CHAINRING_TEETH / COG_TEETH)`.
     The KICKR computes its simulated speed as `cadence * physicalRatio * circumference'`, which is
     exactly the speed in the virtual gear. The trainer firmware then applies the full road physics
     itself. Zwift's grade, weight, Crr and Cw are passed on unchanged.
   - Replaces the original grade scaling `grade * (ratio/2.4)^0.8`, which has no effect at 0 % grade.
     The original method is still available by commenting out the define.
   - Defaults: 52T chainring, Zwift Cog 14T, 2096 mm reference wheel (`src/config/configKickr.h`).
2. **Unit fix for Set Wheel Circumference (0x48):** the value is sent in 0.1 mm (the original sent whole mm,
   i.e. a 10x too small wheel).
3. **Simulation parameters (0x43)** use rider + bike weight and Zwift's Crr/Cw (with plausibility check and
   configurable scaling); they are re-sent after ERG blocks and after reconnects.
4. **Write queue** no longer drops trainer commands silently when full.
5. **Power and cadence on Zwift's Virtual Shifting channel** are sent on every trainer measurement
   (originally only when Zwift sent a command, and with cadence always 0). Cadence is derived from the
   Cycling Power Measurement crank revolution data.
6. **Logging off by default** (`GLOBAL_DEBUG` in `src/config/configDebug.h`), because every log line added
   Serial output plus `delay(2)` inside the Bluetooth callbacks.
7. **Trainer filter** (`TRAINER_FILTER` in `src/config/configNimBLE.h`): connect only to one KICKR by
   (part of) its name or MAC address. Set to `"86F8"` in this fork.
8. **Current gear / gear ratio** exposed as `UTILS::currentGear` / `UTILS::currentGearRatio` (used by the
   dongle display in [Premumski/Kickr-Dongle-VS](https://github.com/Premumski/Kickr-Dongle-VS)).

9. **Live telemetry** (`src/Telemetry.h/.cpp`, new): power, cadence and measurement rate from the KICKR,
   Zwift's requests (mode, gear, grade, ERG target, weight), everything sent to the KICKR (wheel
   circumference, grade, ERG, simulation parameters), KICKR response time of each command and an event
   log. Used by the live web page of [Premumski/Kickr-Dongle-VS](https://github.com/Premumski/Kickr-Dongle-VS).

## Protocol references (information only, no code copied)

- Wheel circumference unit (0.1 mm) and Wahoo command layout: GoldenCheetah (`src/Train/BT40Device.cpp`),
  qdomyos-zwift (`src/devices/wahookickrsnapbike`), jvivenot/KickrShiftr (Wahoo app sniff).
- Wheel circumference approach for Virtual Shifting: qdomyos-zwift.

## Status

Compiles for ESP32-S3 (Arduino-ESP32 3.3.10, NimBLE-Arduino 2.6.0). Not yet verified on a real KICKR.
See `WAHOO_CRR_SCALE` in `configKickr.h` for the one parameter whose scaling is uncertain.
