# StadiaCast ESP32 — hotkeys fork

Fork of [erikb-lab/stadiacast-esp32](https://github.com/erikb-lab/stadiacast-esp32)
(based on **v1.8.9**), version string `1.8.9-hotkeys.N`.
Upstream's own `README.md` is unchanged and still describes the hardware, flashing
and the Web UI. This file only describes what this fork adds.

## What's different

### Configurable hotkeys (Web UI → *Mode Hotkeys*)
Eight actions each have their own button combination, stored in NVS:

| Action | Default |
|---|---|
| Stadia HID | Menu + Options + A |
| XInput | Menu + Options + X |
| DualShock 4 | Menu + Options + L1 |
| Switch Pro | Menu + Options + R1 |
| PS3 (DS3) | Menu + Options + L3 |
| Auto-OTA update | Menu + Options + B |
| USB Bootloader | Menu + Options + Y |
| Home Wi-Fi uplink on/off | Menu + Options + R3 |

Hold the combo for 2 seconds with only those buttons pressed.

The sentences in the Web UI that mention a hotkey (Auto-OTA, uplink, USB bootloader)
read the live combo from the list, and show a red **Hotkey disabled** when it is empty,
so the text can never disagree with the configuration.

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

### Home Wi-Fi uplink for debugging (`wifi_uplink.c`)
The dongle can join your home Wi-Fi as a station **while still serving the controller's
SoftAP** (APSTA). Your PC then stays on its normal network (with internet) and reaches the
Web UI/API at `http://stadiacast.local` (mDNS) or by IP, without joining the dongle's AP.

- Configure it in the *Home Wi-Fi / LAN Auto-OTA* card, ticking **Also stay connected for
  debug**. Credentials are stored in NVS (`up_ssid` / `up_pass`), separate from the
  OTA-only `sta_ssid` / `sta_pass`. Via the API: `POST /api/settings {"up_ssid","up_pass"}`.
- `/api/status` adds `uplink_configured`, `uplink_enabled`, `uplink_connected`,
  `uplink_ssid`, `uplink_ip`. (Note: `/api/status` needs an `Accept: application/json`
  header, otherwise it answers `406`.)
- **Radio cost.** There is one radio. Once the uplink associates, the SoftAP is moved to the
  router's channel (APSTA rule), which can drop an already-joined controller for a moment,
  and a crowded home channel adds jitter versus the fixed channel 1. The STA also retries
  `esp_wifi_connect()` immediately on every disconnect (no backoff yet), which scans
  channels and can stall the AP while the router is away. None of this was measured on
  hardware; it is from reading the code.
- **Hotkey on/off** (default Menu + Options + R3, hold 2 s): toggles a persisted flag
  (`up_en`) and **reboots**. Off = the dongle boots in plain AP mode: no STA, no scans,
  no mDNS, identical to a build without the feature. One long rumble pulse = off, two
  short pulses = on. With no Home Wi-Fi saved the combo only gives a warning pulse.
  Saving new credentials re-enables the uplink. Leave it off for normal play.

### Optional pre-gzipped Web UI (`CONFIG_WEBUI_GZIP_STATIC`)
Two build variants of the same source, to compare:

| | default | gzip (`CONFIG_WEBUI_GZIP_STATIC=y`) |
|---|---|---|
| Web UI page on the wire | 23,447 bytes | 7,608 bytes (-68%) |
| Firmware image (`.bin`) | 1,683,760 bytes | 1,668,112 bytes (-15,648 bytes, ~0.9%) |
| Response | plain `text/html` | `Content-Encoding: gzip` |

The page is **not duplicated**: `main/webui_gzip_gen.py` extracts the `k_index_html`
literal from `web_ui.c` at build time, gzips it and generates `webui_gzip_blob.c`
(`g_webui_gz`, `g_webui_gz_len`). Editing the page in `web_ui.c` and rebuilding
regenerates it. The ESP32 never compresses at runtime, so there is no per-request CPU
cost. Verified on hardware: the gzip build serves the page with the expected
`Content-Encoding: gzip` and length, and the Web UI works. Load time and long-run
stability were **not** measured.

The option defaults to off. To build the gzip variant in its own build dir, give it its
own sdkconfig (otherwise both variants share the project-root `sdkconfig`):

```sh
idf.py -B build_quad_gzip \
  -DSDKCONFIG="sdkconfig.gzip" \
  -DSDKCONFIG_DEFAULTS="sdkconfig.defaults;sdkconfig.defaults.quad;sdkconfig.defaults.gzip" \
  set-target esp32s3
idf.py -B build_quad_gzip -DSDKCONFIG=sdkconfig.gzip build
```

Toggling the option by hand-editing `sdkconfig` is not enough (the CMake conditional is
evaluated at configure time); use a `sdkconfig.defaults.*` file at `set-target` time, or
`fullclean` and `set-target` again.

### PS4 / DualShock 4 mode changes
See [`PS4-COMPAT.md`](PS4-COMPAT.md) for the test results. In short:
the endless pairing loop is fixed (the host address the console writes with `SET 0x13`
is echoed back in `GET 0x12`), and the DS4 report/descriptors were aligned to a real
CUH-ZCT2x (idle input status byte `0x1b`, device class 0, self-powered 500 mA config,
HID `bInterval` 5). **A PS4 still does not accept the dongle as a controller**; the cause
is not established. Switch Pro and XInput work.

## Release 1.8.9-hotkeys.4

First stable release of this fork.

- Web UI is served pre-gzipped by default (page 25,485 -> 8,234 bytes, -67.7%).
  Turn it off with `CONFIG_WEBUI_GZIP_STATIC=n` for debugging.
- Includes the DNS-sink stack overflow fixes, uplink reconnect backoff, signaling
  semaphore fixes, OTA download yield and LED error logging.
- OTA source selector in the Web UI (this fork / original / custom URL) and a
  "Check for updates" button. The default OTA URL matches the board variant
  (quad PSRAM / octal PSRAM / no PSRAM).
- New simple "Stadia Tools" flasher page on GitHub Pages.

## Experimental channel

Experimental builds (branch `ultra-optimized`: zero-copy DTLS rx, deadzone `sqrtf`
early-out) are published as a rolling pre-release tagged `experimental`. In the Web UI
choose *Update source -> This fork - experimental build*; choose *This fork - latest
release* to go back to stable. Both directions work over the air.

## Ultra-optimized branch

Same as the release candidate plus two hot-path changes (no behavior change intended):
- DTLS receive path: `dtls_bio_recv` reads straight from the UDP receive buffer instead
  of a per-link copy (one `memcpy` less per packet, and 2 KB less RAM per link).
- Radial deadzone: integer squared-magnitude early-out, so `sqrtf` only runs when the
  stick is outside the deadzone.

Gains are microseconds, far below Wi-Fi jitter; kept as a separate branch on purpose.

## Building

Same as upstream: ESP-IDF v5.5.4. The new `espressif/mdns` component is fetched on the
first build (needs internet). For SuperMini-class boards (4 MB flash, 2 MB quad PSRAM):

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

Board caveats: the status LED (GPIO21) and the "serial/flash mode at boot" pin (GPIO1
grounded) are written for the XIAO ESP32-S3. On a SuperMini there may be no LED on
GPIO21, so a dark LED says nothing about whether the firmware is running. Check
`/api/status` instead. The application console is on UART0, not on the native USB port
(which is the gamepad at runtime), so serial logs are not available over that cable;
`GET /api/usb-log` (enable it in the Web UI) shows the USB handshake.

Updating a running dongle without a serial port: `POST` the app `.bin` as the raw body to
`/api/ota` (what the Web UI upload does), e.g. `curl -X POST --data-binary
@build_quad/stadiacast-esp32.bin -H 'Accept: application/json' http://<ip>/api/ota`.

## Credits and license

- This fork's own changes: Copyright (c) 2026 JostenSyon, **GPL-3.0-or-later**
  ([`LICENSE`](LICENSE)). Free to use, copy and modify; anything you distribute that
  includes this code, paid or free, must ship its source under the same license and keep
  the copyright notices.
- Upstream code ([erikb-lab/stadiacast-esp32](https://github.com/erikb-lab/stadiacast-esp32))
  is not ours and is **not relicensed** by this fork. The upstream repository has no
  license file; its author gave permission to fork and modify it, but no formal license
  has been published. The GPL above covers only the changes made in this fork.
  All credit for the project goes to the upstream author and to
  [jkfran/stadiacast](https://github.com/jkfran/stadiacast) (MIT, see
  [`LICENSES/`](LICENSES/MIT-jkfran-stadiacast.txt)).
- ESP-IDF and the components in `managed_components/` keep their own licenses.
- No Google firmware or proprietary code is included. The TLS private key
  (`main/certs/privkey.pem`) is not part of this repository and must never be committed.
- Google and Stadia are trademarks of Google LLC. Not affiliated with or endorsed by Google.
