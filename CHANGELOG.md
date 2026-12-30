# Changelog

All notable changes to this project are documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.1.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [v1.1.3] - 2026-12-30

In `wifi` mode, the display no longer stays awake for 15 seconds on every one-minute clock wake.

### Fixes

- Clock wakes in `wifi` mode go straight to drawing. They waited 15 seconds for MQTT data although the radio is off. `espnow` mode was not affected.
- The Home Assistant example no longer mentions a room temperature sensor that the display does not have.

### Testing

- The wait was measured with the wake script on a PC: 15 s before, 0 s after. The fix has not been measured on a display.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.1.2...v1.1.3)

## [v1.1.2] - 2026-12-11

Fixes the 11 dBm ESP-NOW TX power clamp, the 31 s Wi-Fi fallback scan timeout, and unnecessary Wi-Fi fallbacks on transient ESP-NOW misses.

### Fixes

- Raise `wifi.output_power` from `11dBm` to `20dBm` and pass `80` (20 dBm) to `esp_wifi_set_max_tx_power()`. The previous `11dBm` setting compiled `CONFIG_ESP_PHY_MAX_WIFI_TX_POWER=11` into the PHY init table, silently clamping runtime ESP-NOW TX power by 9 dB.
- Call `esp_wifi_stop()` and pause `50 ms` before `wifi.enable` on ESP-NOW to Wi-Fi handoffs so `WiFiComponent::loop()` drains the queued `WIFI_EVENT_STA_STOP` event before `start_connecting()` runs, avoiding the 31 s `WIFI_SCAN_TIMEOUT_MS` stall.
- Widen the ESP-NOW retry window to five `120 ms` polls on the cached channel, followed by a `50 ms` channel scan and a final `120 ms` cached-channel retry to span BLE coexistence and modem-sleep windows on the bridge.
- Track consecutive ESP-NOW misses in RTC RAM (`espnow_miss_count`) and keep cached weather across one or two transient misses, falling back to Wi-Fi only after three consecutive misses, on cold boot, or when `prevent_sleep` is requested.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.1.1...v1.1.2)

## [v1.1.1] - 2026-12-09

Fixes spurious Wi-Fi fallbacks, slow fallback handoff, and clock lag in ESP-NOW sync mode.

### Fixes

- Retry the cached ESP-NOW channel up to three times (`100 ms` each) before scanning other channels, and raise the 1 ms ESP-NOW TX burst to 19.5 dBm so a single dropped frame no longer triggers a Wi-Fi fallback.
- Remove the manual `esp_wifi_stop()` / `esp_wifi_deinit()` before `wifi.enable` on fallback/OTA wakes, letting ESPHome's `wifi_lazy_init_()` bind the STA netif without stalling for the 30 s connect timeout.
- Advance the cached Unix timestamp on the ESP-NOW bridge by elapsed uptime (`(millis() - rx_ms) / 1000`) when replying, and sync the PCF8563 RTC whenever drift exceeds 2 s so the clock stays aligned with wall time.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.1.0...v1.1.1)

## [v1.1.0] - 2026-12-09

Cuts active battery draw by roughly 70% with selectable Wi-Fi or ESP-NOW sync, clock-only partial display updates, RTC RAM state, and light sleep during panel refresh.

### Features

- Selectable sync transport (`sync_mode: wifi` or `espnow`) and configurable `sync_interval_min` (default 15 minutes), with automatic Wi-Fi/MQTT fallback for OTA and bridge outages.
- Optional ESP-NOW bridge package (`esphome/espnow-bridge.yaml`) and shared 110-byte binary protocol (`reterminal_espnow_proto.h`) that replaces ~2 s Wi-Fi syncs with ~77 ms radio bursts and works alongside `bluetooth_proxy` on an ESP32-S3.
- Sub-rectangle partial refresh (`104x44` px, 572 bytes at 20 MHz SPI) for 1-minute clock ticks, trimmed busy-wait delays (15 ms), and ESP32 light sleep with GPIO13 wakeup while the panel refreshes.
- `RTC_DATA_ATTR` state storage (`reterminal_rtc.h`) eliminating daily NVS flash writes, 80 MHz CPU clock, QIO flash mode, silent bootloader, and 2-hour fast-full refresh cadence.
- Single retained JSON MQTT payload (`home/reterminal/state`) with Unix epoch time for 6-hourly PCF8563 RTC sync (no SNTP) and local date formatting; radio shuts down before refreshing the display.
- `Last Clock Wake Duration` diagnostic sensor; battery ADC reads moved to sync wakes only; SHT40 sensor removed.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Setup guide](https://github.com/fabianwimberger/reterminal-e1001-weather/blob/v1.1.0/docs/SETUP.md)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.0.3...v1.1.0)

## [v1.0.3] - 2026-11-21

Syncs the vendored e-paper driver with the upstream ESPHome 2026.11 rework and keeps partial refreshes clean on battery displays.

### Fixes

- Skip the panel's own deep sleep on ESP32 shutdowns in partial mode, so the previous-image RAM that partial refreshes compare against survives every deep-sleep cycle. The upstream 2026.11 shutdown hook sleeps the panel unconditionally, which smeared partial refreshes until the next hourly full refresh.

### Dependencies

- Rebase the vendored `epaper_spi` driver onto the upstream 2026.11 rework (EPaperUltraChip base, per-model partial handling, frame-hash skip), keeping the fork's update-count seeding and `set_update_count()`.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.0.2...v1.0.3)

## [v1.0.2] - 2026-11-18

Restores firmware builds for the reTerminal E1001 weather display on ESPHome 2026.11.

### Fixes

- Accept ESPHome's boot log threshold while keeping runtime logging at `ERROR`.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.0.1...v1.0.2)

## [v1.0.1] - 2026-10-02

Adds full firmware compilation coverage for the reTerminal E1001 weather display configuration.

### CI

- Compile the ESP32-S3 firmware, including the patched e-paper driver, on pull requests and pushes to main and develop.
- Retain configuration validation as a separate check.
- Validate and compile locally with ESPHome 2026.9.1 using the example configuration.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Full changelog](https://github.com/fabianwimberger/reterminal-e1001-weather/compare/v1.0.0...v1.0.1)

## [v1.0.0] - 2026-09-19

Initial public release of the battery-powered reTerminal E1001 weather display: an ESPHome configuration that keeps a minute clock ticking while the ESP32-S3 spends almost all of its time in deep sleep, fed by Home Assistant over retained MQTT.

### Features

- Minute clock without Wi-Fi: the on-board PCF8563 RTC seeds the system clock on every wake, SNTP corrects it every 6 hours.
- Network only every 10 minutes: sync wakes read retained MQTT payloads; the rest draw from values persisted in flash.
- Tiered e-paper refresh: partial refresh on every wake, fast full refresh hourly, ghost-clearing full refresh every 6 hours.
- OTA-friendly deep sleep: uploads block sleep via a Home Assistant toggle.
- Diagnostics: room temperature/humidity (SHT40), battery, Wi-Fi signal and wake duration published to MQTT.
- Home Assistant package with sensor-group source entities, plus a step-by-step setup guide mirroring the tested broker/ACL configuration.

### Validation

- `esphome config` validated locally against ESPHome 2026.9.0 and enforced by CI on every push.
- Running on hardware: partial refresh across deep-sleep wakes, hourly fast full and 6-hourly ghost-clearing full refresh verified over multi-day operation.

### Documentation & Links

- [README](https://github.com/fabianwimberger/reterminal-e1001-weather#readme)
- [Setup guide](https://github.com/fabianwimberger/reterminal-e1001-weather/blob/main/docs/SETUP.md)
