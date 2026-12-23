<h1 align="center">Deye HMI</h1>

<p align="center"><b>A 7-inch ESP32-S3 touchscreen that shows the live state of a Deye hybrid inverter<br>and the next power outage on a 24-hour dial.</b></p>

<p align="center">
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml"><img src="https://github.com/shaposhnikoff/esp32-deye-hmi/actions/workflows/ci.yml/badge.svg?branch=main" alt="CI"></a>
  <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases/latest"><img src="https://img.shields.io/github/v/release/shaposhnikoff/esp32-deye-hmi" alt="Latest release"></a>
  <a href="LICENSE"><img src="https://img.shields.io/github/license/shaposhnikoff/esp32-deye-hmi" alt="License: Apache-2.0"></a>
  <img src="https://img.shields.io/badge/MCU-ESP32--S3-E7352C?logo=espressif&amp;logoColor=white" alt="ESP32-S3">
  <img src="https://img.shields.io/badge/ESP--IDF-5.5.1-E7352C?logo=espressif&amp;logoColor=white" alt="ESP-IDF 5.5.1">
  <img src="https://img.shields.io/badge/LVGL-9.3.0-343839" alt="LVGL 9.3.0">
</p>

<p align="center"><b>EN</b> | <a href="README.ru.md">RU</a> | <a href="README.ua.md">UA</a> &nbsp;·&nbsp; <a href="#quick-start">Quick start</a> &nbsp;·&nbsp; <a href="#configuration">Configuration</a> &nbsp;·&nbsp; <a href="docs/architecture.md">Architecture</a> &nbsp;·&nbsp; <a href="docs/troubleshooting.md">Troubleshooting</a> &nbsp;·&nbsp; <a href="https://github.com/shaposhnikoff/esp32-deye-hmi/releases">Releases</a></p>

![Live 24-hour Overview captured from the 7B board](docs/screenshots/overview-7b-live.png)

<p align="center"><sub>Captured from the running Waveshare 7B board on 2026-11-22 with live inverter telemetry and the real group 4.1 outage schedule.</sub></p>

The display targets a Deye SUN-6K-SG05LP1-EU-AM2-P hybrid inverter and runs on a
**Waveshare ESP32-S3-Touch-LCD-7B** (7-inch, 1024x600). It reads telemetry over
Wi-Fi from an existing Prometheus exporter on a Raspberry Pi and never talks
Modbus itself.

> Inverter writes are **disabled**: the backend has no documented write API.
> See [control safety](docs/control-safety.md).

## Why Deye HMI

- **Read-only by design.** The display only sends HTTP `GET /metrics`. The RS485
  link stays with the Raspberry Pi exporter, and nothing on the screen can change
  inverter settings.
- **Outage schedule on the same screen.** A 24-hour dial shows confirmed outage
  intervals for group 4.1 from the public
  [Kyiv-region JSON](https://shaposhnikoff.github.io/kyiv-region-outages/data/kyiv-region.json),
  with a white hand for the current time and amber arcs for outages.
- **Honest data.** Live, stale and offline states are shown with the data age.
  Unknown values render as `--`, never as zero.
- **Battery runtime estimate.** Based on 20 kWh combined capacity, a 20% reserve
  and a five-minute average of the measured house load.
- **Tested on the host.** Parser, model, freshness, history, outage dial and
  control-safety logic live in a portable component with unit tests under
  ASan/UBSan. CI also builds the firmware and checks the dependency lock.
- **Shipped on real hardware.** The current Overview was flashed and captured on
  a physical 7B board.

## Features

- Single-screen 24-hour outage dial Overview with hourly ticks, a white
  current-time hand, measured state headline, battery and inverter cards,
  six live detail tiles and a five-minute load average estimate
- Runtime estimate based on 20 kWh combined battery capacity and a 20% reserve
  ([formula](docs/runtime-estimate.md))
- Live / stale / offline indication with data age; unknown values shown as `--`
- Outage JSON downloaded over HTTPS every 10 minutes; `SCHEDULE UNAVAILABLE`
  is shown if the source is missing or stale
- File-based network provisioning, DHCP or static IPv4, DNS and NTP
- Live BMP Overview screenshots and health/schedule/memory metrics over the
  trusted LAN ([details](docs/screenshots.md))
- HTTPS OTA with automatic rollback
- Backlight stays on, regardless of a timeout saved by older firmware

## Screenshots

These LVGL host renders use fixture data, not live schedule data. They come
from the earlier navigation layout, so they still show the bottom bar.

| On battery | On grid |
|---|---|
| ![7B overview on battery](docs/screenshots/host-7b-ok.png) | ![7B overview on grid](docs/screenshots/host-7b-grid.png) |
| **Low battery** | **Schedule unavailable** |
| ![7B overview with low battery](docs/screenshots/host-7b-warn.png) | ![7B overview with schedule unavailable](docs/screenshots/host-7b-schedule-unavailable.png) |

Other preview states: [inverter fault](docs/screenshots/host-7b-fault.png) and
[no data](docs/screenshots/host-7b-stale.png).

<details>
<summary>Previous 5B device screenshots</summary>

These images were captured on the previous 5B firmware while reading the real
exporter. They are kept as historical device evidence, not 7B screenshots.
The detailed screens were recaptured on the 5B interface on 2026-11-21.

| On battery | On grid |
|---|---|
| ![Overview on battery](docs/screenshots/overview.png) | ![Overview on grid](docs/screenshots/overview-grid.png) |
| **Battery** | **Solar** |
| ![Battery](docs/screenshots/battery.png) | ![Solar](docs/screenshots/solar.png) |
| **Grid and load** | **History** |
| ![Grid and load](docs/screenshots/grid.png) | ![History](docs/screenshots/charts.png) |

</details>

## Hardware

| Part | Details |
|---|---|
| Display board | Waveshare ESP32-S3-Touch-LCD-7B (ESP32-S3-WROOM-1-N16R8, 16 MB flash, octal PSRAM) |
| Panel and touch | 1024x600 RGB565 panel, GT911 touch, CH422G I/O expander for LCD power, touch reset and backlight |
| Power | USB-C 5 V |
| Inverter | Deye SUN-6K-SG05LP1-EU-AM2-P hybrid |
| Data source | Deye Prometheus exporter on a Raspberry Pi, port 9101, `GET /metrics` |

Pin mapping and panel timing are in [hardware compatibility](docs/hardware-compatibility.md).
The previous 5B driver is still in the source tree but is not selected by this build.

## Quick start

Requirements: Docker (or a native ESP-IDF v5.5.1 install) and
[uv](https://docs.astral.sh/uv/) for the pinned esptool.

```bash
cp config/network.example.h config/network.local.h
# Edit SSID, password and exporter host in config/network.local.h.
scripts/idf.sh set-target esp32s3 && scripts/idf.sh build   # Docker, ESP-IDF 5.5.1
cd build
uvx --from esptool==4.9.0 esptool.py --chip esp32s3 --port PORT --baud 460800 \
  --before default_reset --after hard_reset write_flash @flash_args
```

`scripts/idf.sh` builds a local `deye-hmi-idf:5.5.1` image from the pinned
`espressif/idf:v5.5.1` base with two small patches (see [build](docs/build.md)).

The profile is saved to NVS at boot and the display connects automatically.
The local file and provisioned binaries contain your password and are excluded
from Git.

### Flashing notes

- Flashing `@flash_args` writes the application and boot metadata and keeps the
  NVS partition.
- For a first flash or recovery, write the merged image at offset `0x0`:
  ```bash
  uvx --from esptool==4.9.0 esptool.py --chip esp32s3 -p PORT -b 460800 write_flash 0x0 \
    dist/deye-hmi-<version>/deye-hmi-<version>-full.bin
  ```
  A merged full image also covers the gaps between partitions and can clear
  existing settings.
- Docker Desktop on macOS cannot pass USB serial devices into containers, so
  flash from the host. On Linux the container can flash directly.
- If the port is not detected, hold BOOT while connecting, then release.
  Press RESET after a serial flash if the board does not restart.

More in [flashing](docs/flashing.md).

### Release images

[GitHub releases](https://github.com/shaposhnikoff/esp32-deye-hmi/releases)
contain the full image, the OTA image (`deye_hmi.bin`) and `SHA256SUMS`.
Public release images contain no network profile, and the current single-screen
UI has no on-screen network settings, so build your own image with
`config/network.local.h` to connect to your Wi-Fi and exporter.

### Without the Pi

Run the mock exporter and set `DEYE_BACKEND_HOST` to your PC:

```bash
cd backend/mock && uv run deye-mock --port 9101
```

Scenarios: `normal`, `soc_drop`, `alarm`, `backend_stale`, `offline`, `timeout`,
`malformed`, `missing_core` ([mock README](backend/mock/README.md)).

## Flash from the browser

Open [https://shaposhnikoff.github.io/esp32-deye-hmi/](https://shaposhnikoff.github.io/esp32-deye-hmi/)
in Chrome or Edge on a computer, connect the board over USB, fill in the Wi-Fi
and exporter settings and press the button. Nothing needs to be installed.

The settings go from the page straight to the board, into a separate `config`
partition. They are not sent anywhere, and the published firmware contains no
passwords. Anyone with physical access to the board can read them from its flash.

The page configures Wi-Fi, the exporter host and port, an optional static IP,
NTP and the polling intervals. It is built by GitHub Actions on every push to
`main` and is published after Pages is turned on once: **Settings → Pages →
Source: GitHub Actions**. Every build also has a `web-flasher` artifact with the
same page.

To build the page yourself, run `make web` and `make web-serve` (needs Docker
and Node.js 22).

## Configuration

Network settings live in `config/network.local.h` (ignored by Git). Copy it from
[`config/network.example.h`](config/network.example.h) and never put a real
password into the template.

| Setting | Meaning |
|---|---|
| `DEYE_WIFI_SSID` | Wi-Fi network name, at most 32 bytes |
| `DEYE_WIFI_PASSWORD` | WPA2 password; empty for an open network |
| `DEYE_BACKEND_HOST` | Exporter host/IP only, without `http://` or `/metrics` |
| `DEYE_BACKEND_PORT` | Exporter port, normally 9101 |
| `DEYE_POLL_INTERVAL_S` | Poll interval, 2-60 seconds |
| `DEYE_STALE_AFTER_S` | Stale threshold, 10-3600 seconds |
| `DEYE_STATIC_IP` | Empty for DHCP; otherwise a static IPv4 address |
| `DEYE_NETMASK`, `DEYE_GATEWAY`, `DEYE_DNS_SERVER` | Required with static IPv4; leave all empty for DHCP |
| `DEYE_NTP_SERVER` | Time server used for HTTPS certificate validation |

The exporter path is always `/metrics`. On boot a new or changed profile is
saved to NVS before Wi-Fi starts; a stored SHA-256 digest prevents rewriting
NVS on every boot. An empty SSID disables profile import and keeps saved
settings. Factory reset clears NVS, but a non-empty profile embedded in the
image is imported again on the next boot; flash a build with an empty SSID to
remove it. Full details: [network configuration](docs/network-config.md).

Other build options are under `idf.py menuconfig` -> *Deye HMI*:

| Option | Default | Purpose |
|---|---|---|
| `CONFIG_DEYE_SCREENSHOT_HTTP` | `y` | LAN screenshots and display diagnostics on HTTP port 80 |
| `CONFIG_DEYE_DEFAULT_BACKEND_PORT` | `9101` | Default exporter port |
| `CONFIG_DEYE_BATTERY_CAPACITY_WH` | `20000` | Combined battery capacity for the runtime estimate; rebuild after adding batteries |
| `CONFIG_DEYE_OTA_ALLOW_HTTP` | `n` | Allow OTA over plain HTTP (development only) |
| `CONFIG_DEYE_TELEMETRY_MAX_BYTES` | `65536` | Maximum accepted `/metrics` payload |

An arbitrary `sdkconfig.local` is not loaded automatically by this project.

## How it works

```text
Raspberry Pi (unchanged)                ESP32-S3-Touch-LCD-7B
+---------------------------+  Wi-Fi   +------------------------------------------+
| Deye exporter :9101       | <------- | telemetry task: HTTP GET /metrics        |
|  Modbus RS485 -> inverter |  GET     |   -> deye_core parser -> inverter_model  |
+---------------------------+          |   -> app_state (mutex) + history         |
Public Kyiv-region JSON -- HTTPS GET ->| outage task -> validated group 4.1 plan  |
                                       |   -> app_state (mutex)                   |
                                       | LVGL task: 500 ms timer copies state     |
                                       |   -> Overview updates labels and dial    |
                                       +------------------------------------------+
```

- Producers parse outside the lock and copy the result into `app_state`.
- The UI never blocks: the snapshot uses a try-lock and skips one tick on contention.
- Only Overview is created at boot; updates change labels and arc angles in place.
- After 60 s of healthy running the OTA image is marked valid, otherwise the
  bootloader rolls back.

More: [architecture](docs/architecture.md), [task model](docs/task-model.md),
[memory model](docs/memory-model.md), [API contract](docs/api-contract.md),
[diagrams](docs/diagrams/overview-state-flow.md).

## Project layout

| Path | Content |
|---|---|
| `main/` | boot sequence |
| `components/deye_core/` | portable parser, model, freshness, history, outage dial, control safety (host-tested) |
| `components/app/` | settings, state, Wi-Fi, telemetry, outage reader, OTA, diagnostics |
| `components/board/` | 7B display/touch/backlight |
| `components/ui/` | LVGL theme, widgets, screens |
| `backend/mock/` | mock exporter (Python, uv) |
| `config/` | network profile template |
| `tests/` | unit tests, host UI checks and real/derived fixtures |
| `scripts/` | build, format, analysis, packaging |
| `docs/` | architecture, API contract, safety, build/flash/release, test results |

## Testing

```bash
scripts/host_tests.sh          # core unit tests (ASan/UBSan) + mock backend tests; needs cmake, cc, uv
scripts/format.sh --check      # clang-format 19.1.7; needs uv
scripts/static_analysis.sh     # cppcheck
scripts/idf.sh build           # firmware build
scripts/package_release.sh     # dist/deye-hmi-<version>/ + tarball
```

GitHub Actions runs lint and format checks, cppcheck, host unit tests and the
firmware build, then verifies that `dependencies.lock` is unchanged and
packages the artifacts. A `v*` tag publishes a GitHub release.
The host UI smoke test renders the real LVGL Overview without ESP32 drivers
(see [tests/ui](tests/ui/README.md)). Latest results:
[test results](docs/test-results.md), [hardware validation](docs/hardware-validation.md).

## Known limitations

- Long-running stability, static IPv4 and OTA/rollback still need hardware validation.
- No inverter writes; no generator metrics; no BMS module data; no backend
  history (on-device history is lost on reboot).
- Grid power sign unverified; battery sign inferred from one sample.
- Plain HTTP, unauthenticated reads (the exporter offers nothing else).
- PIN and Wi-Fi credentials stored in NVS without flash encryption.
- Screenshot diagnostics use unauthenticated HTTP; restrict them to a trusted
  LAN or disable `DEYE_SCREENSHOT_HTTP`.
- English UI only; Cyrillic needs a font build.
- The outage source is a public third-party mirror, not an official DTEK API.
  Only confirmed intervals are shown, and the plan is rejected after 24 hours.
- Network and diagnostics settings pages are not available in the single-screen
  UI. OTA and screen settings cannot be started from the display in this layout.

## Documentation

[Engineering report and implementation status](docs/engineering-report.md) ·
[architecture](docs/architecture.md) · [API contract](docs/api-contract.md) ·
[control safety](docs/control-safety.md) · [writable parameters](docs/writable-parameters.md) ·
[build](docs/build.md) · [flashing](docs/flashing.md) · [release/OTA](docs/release.md) ·
[network file](docs/network-config.md) · [screenshots](docs/screenshots.md) ·
[troubleshooting](docs/troubleshooting.md) · [test results](docs/test-results.md) ·
[hardware validation](docs/hardware-validation.md) ·
[overview state flow](docs/diagrams/overview-state-flow.md) ·
[navigation flow](docs/diagrams/navigation-flow.md)

## License

Apache-2.0, see [LICENSE](LICENSE) and [NOTICE](NOTICE). The Montserrat
ExtraBold font is licensed under SIL OFL 1.1 (see
[components/ui/fonts/OFL.txt](components/ui/fonts/OFL.txt)).
