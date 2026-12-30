# Setup guide

This guide sets up:

- a Mosquitto broker with one user per client
- Home Assistant publishing everything the screen shows as retained MQTT messages
- averaged sensor groups that keep working when a single room sensor drops out
- the display itself, flashed in step 7

This is the setup the display was built and tested with. An [ESP-NOW bridge](#optional-esp-now-bridge) is optional and can be added afterwards. The [README](../README.md) covers what the device does.

## 1. MQTT broker

Any MQTT 3.1.1/5 broker with retained-message support works. The tested setup
is Mosquitto in Docker, with authentication (no anonymous access) and
per-user ACLs:

```yaml
# docker-compose.yml
services:
  mqtt:
    image: eclipse-mosquitto:latest
    restart: unless-stopped
    ports:
      - "1883:1883"
    volumes:
      - ./mosquitto/config:/mosquitto/config
      - ./mosquitto/data:/mosquitto/data
```

`mosquitto/config/mosquitto.conf`:

```conf
allow_anonymous false
listener 1883
persistence true
persistence_location /mosquitto/data/
password_file /mosquitto/config/pwfile
acl_file /mosquitto/config/acl.conf
```

Create two users (then `docker compose restart`):

```bash
mosquitto_passwd -c mosquitto/config/pwfile homeassistant
mosquitto_passwd  mosquitto/config/pwfile reterminal-e1001
```

`mosquitto/config/acl.conf` — Home Assistant may publish anywhere (it also
hosts the MQTT integration and possibly other devices); the display user gets
only what it needs:

```conf
user homeassistant
topic readwrite #

user reterminal-e1001
topic read home/reterminal/#
topic write home/reterminal/status/#
# availability + MQTT discovery for the display's own sensors
topic write reterminal-e1001/status
topic write homeassistant/sensor/reterminal-e1001/#
```

The last two lines use the ESPHome node name (`name:` substitution in
`reterminal-e1001.yaml`, default `reterminal-e1001`). If you rename the node,
change these lines to match.

## 2. Home Assistant MQTT integration

In Home Assistant: **Settings → Devices & Services → Add Integration → MQTT**.
Point it at the broker host/port and the `homeassistant` credentials from
step 1.

## 3. Weather integration

Any weather integration that supports the `weather.get_forecasts` action with
both `daily` and `hourly` forecast types works. The tested one is
**OpenWeatherMap** (free tier is enough): install the integration, enter an
API key, pick your location. Note the resulting entity ID — by default
`weather.openweathermap` — you need it in step 5.

## 4. Source entities

The automations read from four entities. If you only have single sensors
instead of groups, skip the groups and put your entity IDs directly into the
automation (step 5).

| Package entity | Meaning | Tested source |
|---|---|---|
| `sensor.outdoor_temperature` | mean of all outdoor temp sensors, provider included so the display matches its own forecast | sensor group over OpenWeatherMap temp + heat pump outdoor sensor + wall sensors |
| `sensor.outdoor_humidity` | mean of all outdoor humidity sensors | sensor group, same sources |
| `sensor.house_upper_floor` | mean indoor temperature, upper floor | sensor group over room sensors |
| `sensor.house_lower_floor` | mean indoor temperature, lower floor | sensor group over room sensors |

Create the groups once via YAML (or as UI helpers with the same settings —
`type: mean`, `ignore_non_numeric` on). The group definitions are already part
of the package in step 5; the only thing you edit there is the member list.

The weather provider is part of the outdoor averages. The temperature shown
next to the forecast then comes from the same source as the forecast.

Only one indoor reading available? Put the same sensor in both `iu` and `il`
in the automation payload — the display shows their average, which then equals
that one sensor.

## 5. Home Assistant package

Enable packages in `configuration.yaml`:

```yaml
homeassistant:
  packages: !include_dir_named packages
```

Copy the package file in and edit it:

```bash
cp homeassistant/reterminal.yaml /config/packages/reterminal.yaml
```

Replace every line marked `# CHANGE`:

- the four `sensor:` group member lists (step 4) — if you don't want a group,
  delete that group block and put a single entity ID in the matching
  automation condition/payload
- `weather.openweathermap` → your weather entity (3×)
- the `home/reterminal` topic prefix — must match the `topic` substitution in
  `reterminal-e1001.yaml` (default matches, so usually no edit)

Restart Home Assistant. Then check:

- **Developer Tools → States**: `sensor.reterminal_forecast` exists, its
  `daily`/`hourly` attributes contain JSON, and `sensor.outdoor_temperature`,
  `sensor.outdoor_humidity`, `sensor.house_upper_floor`,
  `sensor.house_lower_floor` have numeric states.
- **The automations run**: within a minute, "reTerminal E1001 - Publish State
  to MQTT" and the prevent-sleep automation should have `last_triggered` set.

## 6. Verify end to end

Before flashing, watch the topics from any machine with MQTT access:

```bash
mosquitto_sub -h <broker-host> -u homeassistant -P '<password>' \
  -t 'home/reterminal/#' -v
```

Within a minute you should see `home/reterminal/state` (compact JSON with `ts`,
temperatures, `d`, and `h`) and `home/reterminal/prevent_sleep` with `retain`
set. Retained messages persist on the broker so the device reads them the
moment it subscribes.

## 7. Flash the device

In a clone of the repository:

```bash
python -m venv .venv
.venv/bin/pip install esphome
cp secrets.yaml.example secrets.yaml
```

Fill in Wi-Fi, static IP, OTA password and MQTT in `secrets.yaml`. Use the
credentials of the `reterminal-e1001` user from step 1 (the example file has a
different user name). Then flash over USB:

```bash
.venv/bin/esphome run reterminal-e1001.yaml
```

Later updates go over the air: turn on
`input_boolean.reterminal_prevent_sleep`, wait for the next sync (every 15
minutes by default), run `.venv/bin/esphome upload reterminal-e1001.yaml`, then
turn it off.

## Optional: ESP-NOW bridge

> [!NOTE]
> Skip this section unless you want shorter syncs. The display works without a bridge.

If you want to drop the 15-minute sync wake from ~1.5–2 s of Wi-Fi down to a
~77 ms ESP-NOW burst, you can bridge Home Assistant to the display through any
always-on ESP32 running ESPHome 2026.11+ (tested alongside `bluetooth_proxy`
on an ESP32-S3):

1. Copy `reterminal_espnow_proto.h` next to your bridge YAML.
2. Include `esphome/espnow-bridge.yaml` (or merge its blocks into your bridge
   YAML) and set `reterminal_mac` to the reTerminal's Wi-Fi STA MAC address.
3. Flash the bridge over OTA.
4. In `homeassistant/reterminal.yaml`, uncomment the two optional bridge
   actions (`set_reterminal_state` and `set_reterminal_prevent_sleep`) and
   replace `espnow_bridge` with your bridge's ESPHome node name.
5. In `reterminal-e1001.yaml`, set `sync_mode: espnow` and
   `espnow_bridge_mac` to the bridge's **Wi-Fi STA MAC address** (on ESP32-S3,
   the Bluetooth MAC shown in Home Assistant is `STA MAC + 2`).
6. Flash the display again, as in step 7.

The reTerminal auto-discovers the bridge's Wi-Fi channel (1–13) on first sync
and caches it in RTC RAM. Turning on `input_boolean.reterminal_prevent_sleep`
sets a hold flag in the ESP-NOW reply so the display brings up Wi-Fi for OTA.

## Troubleshooting

| Symptom | Cause | Fix |
|---|---|---|
| Display shows stale values forever | topic prefix mismatch between ESPHome `topic` substitution and the package | make both `home/reterminal` |
| `--:--` clock, everything else fine | RTC never seeded | first sync wake needs HA's `home/reterminal/state` payload with `ts`; check `sensor.reterminal_*` discovery entities appeared |
| ESP-NOW falls back to Wi-Fi | wrong bridge MAC (e.g. BLE MAC instead of Wi-Fi STA MAC) or bridge offline | verify bridge's Wi-Fi STA MAC and that `esphome.<bridge>_set_reterminal_state` runs |
| Forecast area blank | `sensor.reterminal_forecast` unavailable | weather entity wrong or provider doesn't support `weather.get_forecasts` |
| Outdoor fields blank | outdoor group has no numeric members | fix group members; check the automation's `last_triggered` |
| Battery % jumps oddly | calibration table in the YAML is for the tested cell | edit the `calibrate_linear` rows for your pack |
