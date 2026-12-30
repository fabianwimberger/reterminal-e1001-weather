# reTerminal E1001 Weather Display

[![CI](https://github.com/fabianwimberger/reterminal-e1001-weather/actions/workflows/ci.yml/badge.svg)](https://github.com/fabianwimberger/reterminal-e1001-weather/actions/workflows/ci.yml)
[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

Battery-powered ESPHome clock and weather display for the Seeed reTerminal E1001 (7.5" monochrome e-paper), fed by Home Assistant over MQTT or ESP-NOW.

**[Setup guide](docs/SETUP.md)** · [How it works](docs/HOW_IT_WORKS.md) · [Releases](https://github.com/fabianwimberger/reterminal-e1001-weather/releases)

![reTerminal E1001 on a wall showing time, date, indoor and outdoor readings, a 5-day and a 12-hour forecast](docs/display.jpg)

![The screen in summer, rain, snow and with a low battery, one after the other](docs/screen.gif)

The screen as the firmware draws it, with example data.

## Background

With stock ESPHome (API connection, full refresh every update), the reTerminal E1001 drains its battery and flashes the whole panel every minute. This config keeps the clock running from deep sleep: 14 of 15 wakes never use the radio and redraw only the clock.

## Features

- **Minute clock without Wi-Fi** — the on-board PCF8563 RTC sets the time on every wake, and Home Assistant corrects it without SNTP
- **Two sync modes** — Wi-Fi and MQTT with no extra hardware, or ESP-NOW through an always-on ESP32 with Wi-Fi as fallback
- **Quiet refreshes** — partial refresh for clock ticks and syncs, a full refresh only every 2 hours
- **No flash writes in daily use** — state is kept in RTC memory during deep sleep
- **Updates over the air** — a Home Assistant toggle keeps the display awake for the upload
- **Diagnostics** — battery, signal strength, chip temperature and wake durations are published to MQTT

## Quick Start

You need:

- a Seeed reTerminal E1001 and a USB cable for the first flash
- Home Assistant with a weather entity that has daily and hourly forecasts
- an MQTT broker that Home Assistant and the display both connect to
- Python on the computer you flash from

```bash
git clone https://github.com/fabianwimberger/reterminal-e1001-weather.git
cd reterminal-e1001-weather

python -m venv .venv
.venv/bin/pip install esphome

cp secrets.yaml.example secrets.yaml   # Wi-Fi, static IP, MQTT, OTA password
.venv/bin/esphome run reterminal-e1001.yaml   # first flash over USB
```

On the Home Assistant side, enable [packages](https://www.home-assistant.io/docs/configuration/packages/), copy the package file, replace every line marked `# CHANGE` with your entity IDs and restart Home Assistant:

```bash
cp homeassistant/reterminal.yaml /config/packages/reterminal.yaml
```

The [setup guide](docs/SETUP.md) has the whole tested setup, including Mosquitto with per-user ACLs.

> [!TIP]
> To update over the air, turn on `input_boolean.reterminal_prevent_sleep` in Home Assistant. At its next sync (every 15 minutes by default) the display stays on Wi-Fi, ready for `esphome upload`. Turn it off afterwards.

## How It Works

```mermaid
flowchart LR
    ha([Home Assistant<br/>weather, sensors]):::ext --> broker[MQTT broker<br/>retained state]
    broker --> device[reTerminal<br/>syncs every 15 min]
    device --> panel([E-paper<br/>redrawn every minute]):::out
    ha -.-> bridge[ESP32 bridge<br/>optional]
    bridge -. ESP-NOW .-> device
    classDef default fill:#868d8614,stroke:#868d86
    classDef ext stroke:#868d86,stroke-dasharray:4 3
    classDef out fill:#3f8fd666,stroke:#3f8fd6
```

- Home Assistant publishes one retained JSON message every minute with the readings, the forecast and the time.
- The display wakes every minute. Every 15 minutes it fetches that message, otherwise it draws the clock and goes back to deep sleep.
- In `espnow` mode the bridge hands over the same data in a short radio exchange instead.

[How it works](docs/HOW_IT_WORKS.md) covers the wake cycle, refresh tiers and the display driver patch.

## Configuration

Substitutions at the top of `reterminal-e1001.yaml`:

| Variable | Default | Description |
|---|---|---|
| `name` | `reterminal-e1001` | ESPHome node name and hostname |
| `friendly_name` | `reTerminal E1001` | Display name in Home Assistant |
| `topic` | `home/reterminal` | MQTT topic prefix; must match `homeassistant/reterminal.yaml` |
| `sync_mode` | `wifi` | `wifi` or `espnow`, see below |
| `espnow_bridge_mac` | `AA:BB:CC:DD:EE:FF` | Wi-Fi STA MAC address of the bridge, only for `espnow` |
| `sync_interval_min` | `15` | Minutes between syncs, aligned to the clock |

Secrets in `secrets.yaml`:

| Variable | Description |
|---|---|
| `wifi_ssid`, `wifi_password` | Wi-Fi credentials |
| `static_ip`, `gateway`, `subnet`, `dns` | Static IP; skipping DHCP shortens Wi-Fi wakes |
| `mqtt_broker`, `mqtt_username`, `mqtt_password` | MQTT broker Home Assistant publishes to |
| `ota_password` | Password for uploads over the air |

The time zone is taken from the computer that compiles the firmware; add `timezone:` to the `pcf8563` time platform to override it. Once Home Assistant has discovered the status entities, you can set `mqtt: discovery: false` in `reterminal-e1001.yaml` to stop re-publishing discovery messages on every Wi-Fi sync.

### Sync mode

| `sync_mode` | Extra hardware | Radio time per sync | Estimated use, 2000 mAh battery |
|---|---|---|---|
| `wifi` (default) | None, only the MQTT broker | about 1.5 to 2 s | 15 to 22 mAh a day, 3 to 4 months |
| `espnow` | Any always-on ESP32, for example a Bluetooth proxy | about 77 ms | 11 to 16 mAh a day, 4 to 6 months |

In `espnow` mode the display still needs the Wi-Fi settings: it falls back to Wi-Fi after three missed syncs in a row, at a cold start and while prevent sleep is on. See [the ESP-NOW bridge](docs/SETUP.md#optional-esp-now-bridge).

Independent project, not affiliated with Seeed Studio, ESPHome or Home Assistant.

## License

[MIT](LICENSE) for everything except `external_components/epaper_spi`, which is modified ESPHome code under [its own license](external_components/epaper_spi/LICENSE).

### Third-Party Licenses

| Component | License | Source |
|---|---|---|
| `external_components/epaper_spi` (patched ESPHome component) | GPLv3 (C++) / MIT (Python) | [esphome/esphome](https://github.com/esphome/esphome) |
| Material Design Icons webfont (downloaded at build time) | Apache 2.0 | [Templarian/MaterialDesign-Webfont](https://github.com/Templarian/MaterialDesign-Webfont) |
| Inter font (downloaded at build time) | SIL OFL 1.1 | [Google Fonts](https://fonts.google.com/specimen/Inter) |
