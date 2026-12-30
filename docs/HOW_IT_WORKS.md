# How it works

The display spends most of its time in deep sleep and wakes just after each full minute. The [README](../README.md) shows the data path, the [setup guide](SETUP.md) the installation.

## Screen layout

![Screen on a summer afternoon: header, three readings, 5-day forecast and 12-hour forecast](screen-summer.png)

| Area | Shows |
|---|---|
| Header | Time, date, Wi-Fi signal and battery level |
| Left column | Outdoor temperature, outdoor humidity and indoor temperature (average of both zones) |
| Right of it | Weather, high and low for 5 days |
| Bottom | Weather, time, temperature, chance of rain and wind for 12 hours |

![Screen on a rainy morning with rain and pouring icons and high chances of rain](screen-rain.png)

![Screen on a winter morning with snow, fog and temperatures below zero](screen-winter.png)

![Screen on a spring evening with night and fog icons, weak Wi-Fi and 12 % battery](screen-low-battery.png)

These pictures come from the firmware's display code with example data, not from a panel.

## Wake cycle

```mermaid
stateDiagram-v2
    state "Deep sleep" as Sleep
    state "Clock wake, radio off" as Clock
    state "ESP-NOW sync" as Now
    state "Wi-Fi and MQTT sync" as Wifi
    state "Redraw screen" as Draw
    state "Held awake" as Held

    [*] --> Wifi: first start, wifi mode
    [*] --> Now: first start, espnow mode
    Sleep --> Clock: other minutes
    Sleep --> Wifi: sync due, wifi mode
    Sleep --> Now: sync due, espnow mode
    Now --> Draw: reply, or 1st and 2nd miss
    Now --> Wifi: 3rd miss, no data yet, or hold
    Wifi --> Draw
    Clock --> Sleep
    Draw --> Sleep
    Draw --> Held: prevent sleep is on
    Held --> Sleep: switched off
```

| Wake | When | What happens |
|---|---|---|
| Clock | Every minute that is not a sync | Takes the time from the RTC and redraws the clock |
| Sync | Minutes divisible by `sync_interval_min` (15) | Fetches new data, then redraws the whole screen |
| Extra sync | No data yet, no valid time, or right after an update over the air | Same as a sync; after an update it always uses Wi-Fi |

A clock wake redraws a 104×44 pixel window (572 bytes), and the ESP32-S3 sleeps lightly while the panel is busy. Weather, signal, battery and wake durations stay in RTC memory across deep sleep.

While prevent sleep is on, the display stays on Wi-Fi and does not redraw the screen again.

## ESP-NOW sync

Used with `sync_mode: espnow` and the [optional bridge](SETUP.md#optional-esp-now-bridge).

```mermaid
sequenceDiagram
    participant HA as Home Assistant
    participant B as ESP32 bridge
    participant D as reTerminal
    HA->>B: state, every minute
    Note over D: wakes for a sync
    D->>B: poll with battery and diagnostics
    B->>D: state packet, 110 bytes
    B->>HA: telemetry event
    Note over HA: publishes it to the MQTT status topics
```

The display tries the last working Wi-Fi channel first, then scans channels 1 to 13, and remembers the channel that answered. A miss keeps the cached weather. After three misses in a row it falls back to Wi-Fi and MQTT.

## Screen refresh

| Refresh | When |
|---|---|
| Partial | Clock ticks and syncs |
| Fast full | Every 2 hours, one minute after each 6-hour refresh, and when the time is not valid |
| Full, clears ghosting | Every 6 hours (00:00, 06:00, 12:00, 18:00) |

Partial refresh compares against the previous image held by the panel controller. The panel is therefore kept out of its own deep sleep between wakes (about 26 µA standby). The 6-hourly full refresh puts it to sleep, and the wake after that starts over with a fast full refresh.

## Clock

The system time comes from the PCF8563 RTC on every wake, so drawing never waits for the network. Home Assistant sends its Unix time with the data. The RTC is corrected every 6 hours, and in `espnow` mode also at any sync where it is more than 2 seconds off.

## Display driver patch

`external_components/epaper_spi` is a local copy of ESPHome's `epaper_spi` component with a few changes:

- the update counter is seeded from the reset reason, so a wake from deep sleep can start with a partial refresh
- `set_update_count()`
- no panel deep sleep in partial mode
- partial windows for part of the screen
- shorter busy delays
- ESP32 light sleep while waiting on `BUSY`
