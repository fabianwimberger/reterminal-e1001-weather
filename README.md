# reTerminal E1001 Weather Display

[![CI](https://github.com/fabianwimberger/reterminal-e1001-weather/actions/workflows/ci.yml/badge.svg)](https://github.com/fabianwimberger/reterminal-e1001-weather/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

![reTerminal E1001 running the weather display](docs/display.jpg)

Battery-powered ESPHome weather and clock dashboard for the Seeed reTerminal E1001 (7.5" mono e-paper), fed by Home Assistant over MQTT or ESP-NOW.

## Background

The reTerminal E1001 is a nice wall display, but the stock approach (ESPHome API, a full refresh every update) drains the battery and flashes the whole panel black and white every minute. This config keeps the clock ticking every minute while the ESP32-S3 spends almost all of its time in deep sleep: most wakes never touch the radio, update only the clock sub-window in RTC RAM with light sleep during panel refresh, and go straight back to deep sleep.

## Features

- **Minute clock without Wi-Fi** — the on-board PCF8563 RTC seeds the system clock on every wake; Home Assistant's Unix epoch timestamp corrects it every 6 hours without SNTP
- **Two power-saving sync modes** — direct Wi-Fi + retained MQTT (`sync_mode: wifi`, no extra hardware) or ~77 ms ESP-NOW binary bursts via any always-on ESP32 (`sync_mode: espnow`), with automatic Wi-Fi/MQTT fallback
- **Clock-only partial window & light sleep** — 1-minute ticks transfer only 572 bytes (`104×44` px) at 20 MHz SPI and put the ESP32-S3 into light sleep while waiting on the panel's `BUSY` pin
- **Zero daily NVS flash writes** — weather state, signal quality, battery %, and wake timings persist in `RTC_DATA_ATTR` slow memory across deep sleep
- **Tiered e-paper refresh** — partial refresh on 1-minute ticks and 15-minute syncs, fast full refresh every 2 hours, ghost-clearing full refresh every 6 hours
- **Single compact MQTT payload** — Home Assistant packs temperatures, 5-day/12-hour forecasts, and epoch time into one retained JSON message; the date is formatted locally from the RTC
- **OTA-friendly deep sleep** — an OTA upload blocks sleep, and a Home Assistant toggle (`input_boolean.reterminal_prevent_sleep`) keeps the device awake on Wi-Fi on demand (in `espnow` mode, the bridge passes the hold flag and the display brings up Wi-Fi automatically)
- **Diagnostics** — battery voltage/level, signal strength, chip temperature, and sync/clock wake durations published to MQTT

## Quick Start

```bash
git clone https://github.com/fabianwimberger/reterminal-e1001-weather.git
cd reterminal-e1001-weather

python -m venv .venv
.venv/bin/pip install esphome

cp secrets.yaml.example secrets.yaml   # Wi-Fi, static IP, MQTT, OTA password
.venv/bin/esphome run reterminal-e1001.yaml   # first flash over USB
```

Home Assistant side:

```bash
cp homeassistant/reterminal.yaml /config/packages/reterminal.yaml
# replace every line marked "# CHANGE" with your entity IDs, then restart Home Assistant
```

This needs an MQTT broker (Home Assistant + the display both connect to it) and a weather entity with daily + hourly forecasts. The exact tested setup — Mosquitto with per-user ACLs, mean-group source entities, and every step in between — is written out in the [Setup Guide](docs/SETUP.md).

Later updates go over the air. Turn on `input_boolean.reterminal_prevent_sleep` in Home Assistant before the next sync wake (every 15 minutes by default) so the display stays on Wi-Fi long enough for `esphome run` / `esphome upload`.

## Power Saving Modes

Choose the sync transport with `sync_mode` in `reterminal-e1001.yaml`. Both modes run at 80 MHz CPU, QIO flash, RTC-RAM state, 20 MHz SPI, clock-only partial window, and GPIO13 light sleep during panel refresh:

| Mode | Extra hardware | Sync radio time | Est. daily draw (2000 mAh) |
|---|---|---:|---|
| `wifi` *(default)* | None (MQTT broker only) | ~1.5–2 s Wi-Fi + MQTT | ~15–22 mAh/day (~3–4 months) |
| `espnow` | Any always-on ESP32 (e.g. Bluetooth proxy) | ~77 ms ESP-NOW (110 B) | ~11–16 mAh/day (~4–6 months) |

In `espnow` mode, Wi-Fi stays configured as an automatic fallback whenever `input_boolean.reterminal_prevent_sleep` is on (for OTA) or if the bridge is unreachable. See [Setup Guide](docs/SETUP.md#7-optional-esp-now-bridge) and [esphome/espnow-bridge.yaml](esphome/espnow-bridge.yaml).

## How It Works

```
Home Assistant ──(retained MQTT / optional ESP-NOW bridge, every minute)──► broker / bridge
                                                                                  │
reTerminal:  wake every 60 s (minute-aligned)
   ├─ 14 of 15 wakes: RTC time + RTC RAM ──► 104x44 partial refresh (light sleep) ──► deep sleep
   └─ every 15 min:   ESP-NOW (~77 ms) or Wi-Fi/MQTT ──► radio off ──► refresh ──► deep sleep

refresh tier:  every 6 h   plain full (panel deep-sleeps, clears ghosting)
               every 2 h   fast full
               otherwise   partial
```

Partial refresh compares against the panel controller's previous-image RAM. The panel is kept out of its own deep sleep between wakes (~26 µA standby) so that RAM survives; the 6-hourly full refresh deep-sleeps it, and the wake after that starts over with a fast full refresh.

This uses a small local patch to ESPHome's `epaper_spi` component (seeding the update counter from the reset reason, `set_update_count()`, skipping panel deep sleep in partial mode, sub-rectangle partial windows, trimmed busy delays, and ESP32 light sleep while waiting on `BUSY`), vendored in `external_components/`.

## Configuration

Substitutions at the top of `reterminal-e1001.yaml`:

| Variable | Default | Description |
|---|---|---|
| `name` | `reterminal-e1001` | ESPHome node name / hostname |
| `friendly_name` | `reTerminal E1001` | Display name in Home Assistant |
| `topic` | `home/reterminal` | MQTT topic prefix; must match `homeassistant/reterminal.yaml` |
| `sync_mode` | `wifi` | `wifi` (direct Wi-Fi + MQTT) or `espnow` (via an ESP32 bridge) |
| `espnow_bridge_mac` | `AA:BB:CC:DD:EE:FF` | Wi-Fi STA MAC address of the ESP-NOW bridge (only used when `sync_mode: espnow`) |
| `sync_interval_min` | `15` | Sync cadence in minutes (aligned to the clock) |

Secrets (`secrets.yaml`):

| Variable | Description |
|---|---|
| `wifi_ssid`, `wifi_password` | Wi-Fi credentials |
| `static_ip`, `gateway`, `subnet`, `dns` | Static IP; skipping DHCP shortens Wi-Fi wakes |
| `mqtt_broker`, `mqtt_username`, `mqtt_password` | MQTT broker Home Assistant publishes to |
| `ota_password` | OTA upload password |

The time zone is taken from the machine that compiles the firmware; add `timezone:` to the `pcf8563` time platform to override it. The date header is formatted locally from the RTC. After Home Assistant discovers the status entities once, you can set `mqtt: discovery: false` in `reterminal-e1001.yaml` to skip re-publishing discovery payloads on Wi-Fi syncs.

## License

MIT — see [LICENSE](LICENSE). MIT applies to everything except
`external_components/epaper_spi`, which is GPLv3 from ESPHome, modified.

### Third-Party Licenses

| Component | License | Source |
|---|---|---|
| `external_components/epaper_spi` (patched ESPHome component) | GPLv3 (C++) / MIT (Python) | [esphome/esphome](https://github.com/esphome/esphome) |
| Material Design Icons webfont (downloaded at build time) | Apache 2.0 | [Templarian/MaterialDesign-Webfont](https://github.com/Templarian/MaterialDesign-Webfont) |
| Inter font (downloaded at build time) | SIL OFL 1.1 | [Google Fonts](https://fonts.google.com/specimen/Inter) |
