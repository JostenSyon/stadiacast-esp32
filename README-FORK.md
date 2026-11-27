# StadiaCast ESP32 — hotkeys fork

Fork of [erikb-lab/stadiacast-esp32](https://github.com/erikb-lab/stadiacast-esp32)
(based on **v1.8.9**), version string `1.8.9-hotkeys.N`.
Upstream's own `README.md` is unchanged and still describes the hardware, flashing
and the Web UI. This file only describes what this fork adds.

## What's different

### Configurable hotkeys (Web UI → *Mode Hotkeys*)
Seven actions each have their own button combination, stored in NVS:

| Action | Default |
|---|---|
| Stadia HID | Menu + Options + A |
| XInput | Menu + Options + X |
| DualShock 4 | Menu + Options + L1 |
| Switch Pro | Menu + Options + R1 |
| PS3 (DS3) | Menu + Options + L3 |
| Auto-OTA update | Menu + Options + B |
| USB Bootloader | Menu + Options + Y |

Hold the combo for 2 seconds with only those buttons pressed.

- **Record:** press *Record*, then press and release the buttons you want.
  Combos are suspended while recording so a live combo can't reboot the dongle
  (auto-expires after 60 s).
- **Conflicts:** if a combo is already used (or one contains the other), the page
  offers to reassign it; the previous action becomes *Disabled*.
- **Clear / Reset defaults** are available per action / for all.
- **Rules:** at least 2 buttons; Assistant and Capture are not allowed, because on
  some Stadia controllers they override every other button in the report (they only
  combine with each other).

### Low-power default on small boards
On quad-PSRAM builds (SuperMini, S3-Zero, Lolin S3 Mini) the Wi-Fi TX power defaults
to **+8 dBm** because those boards run hot. Change it any time in the Web UI.

## Building

Same as upstream: ESP-IDF v5.5.4. For SuperMini-class boards (4 MB flash, 2 MB quad PSRAM):

```sh
idf.py -B build_quad -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.quad" set-target esp32s3
idf.py -B build_quad build
idf.py -B build_quad -p /dev/cu.usbmodemXXXX flash
```

`main/certs/privkey.pem` is **not** in this repository. You need the key matching
`main/certs/fullchain.pem`; see upstream's README ("Certificates"). Do not commit it.

## Updating warning

Version comparison in Auto-OTA is a string equality check against the upstream
release channel. Running Auto-OTA with the default URL would replace this fork with
upstream's firmware. Use a USB flash or upload your own `.bin` in the Web UI.

## Status

Tested on a ESP32-S3 SuperMini (FH4R2). Not tested on other boards.

## Credits and license

See [`NOTICE`](NOTICE). All credit for the project goes to the upstream author and to
[jkfran/stadiacast](https://github.com/jkfran/stadiacast).
