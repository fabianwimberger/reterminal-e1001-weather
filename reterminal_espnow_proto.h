#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

static constexpr uint8_t ESPNOW_PROTO_MAGIC = 0x52;  // 'R'
static constexpr uint8_t ESPNOW_PROTO_VER = 1;
static constexpr uint8_t PKT_TYPE_POLL = 1;
static constexpr uint8_t PKT_TYPE_STATE = 2;

static constexpr uint8_t STATE_FLAG_PREVENT_SLEEP = 0x01;
static constexpr uint8_t STATE_FLAG_VALID_DATA = 0x02;

static constexpr int16_t NAN_I16 = INT16_MIN;
static constexpr int8_t NAN_I8 = INT8_MIN;
static constexpr uint8_t NAN_U8 = 0xFF;

struct __attribute__((packed)) ReTerminalPollPacket {
  uint8_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t flags;
  int16_t room_temp_x10;
  uint8_t room_hum;
  uint8_t battery_pct;
  uint16_t battery_mv;
  int16_t chip_temp_x10;
  uint16_t last_sync_ms;
  uint16_t last_clock_ms;
  int8_t last_rssi;
};

struct __attribute__((packed)) DailySlot {
  char day[4];   // e.g. "Wed\0"
  uint8_t cond;  // 0..14 or 255
  int8_t hi;     // deg C (NAN_I8 if unknown)
  int8_t lo;     // deg C (NAN_I8 if unknown)
};

struct __attribute__((packed)) HourlySlot {
  uint8_t hour;  // 0..23 (NAN_U8 if unknown)
  uint8_t cond;  // 0..14 or 255
  int8_t temp;   // deg C (NAN_I8 if unknown)
  uint8_t prec;  // 0..100 % (NAN_U8 if unknown)
  uint8_t wind;  // km/h (NAN_U8 if unknown)
};

struct __attribute__((packed)) ReTerminalStatePacket {
  uint8_t magic;
  uint8_t version;
  uint8_t type;
  uint8_t flags;
  uint32_t epoch;
  int16_t outdoor_temp_x10;
  uint8_t outdoor_hum;
  int16_t indoor_upper_x10;
  int16_t indoor_lower_x10;
  DailySlot daily[5];
  HourlySlot hourly[12];
};

static_assert(sizeof(ReTerminalPollPacket) <= 250, "Poll packet exceeds ESP-NOW v1 MTU");
static_assert(sizeof(ReTerminalStatePacket) <= 250, "State packet exceeds ESP-NOW v1 MTU");

inline ReTerminalStatePacket rt_pkt{};

inline int16_t encode_x10(float v) {
  if (std::isnan(v)) return NAN_I16;
  long r = lroundf(v * 10.0f);
  if (r < -32767) r = -32767;
  if (r > 32767) r = 32767;
  return static_cast<int16_t>(r);
}

inline float decode_x10(int16_t v) {
  return v == NAN_I16 ? NAN : v / 10.0f;
}

inline int8_t encode_i8(float v) {
  if (std::isnan(v)) return NAN_I8;
  long r = lroundf(v);
  if (r < -127) r = -127;
  if (r > 127) r = 127;
  return static_cast<int8_t>(r);
}

inline float decode_i8(int8_t v) {
  return v == NAN_I8 ? NAN : static_cast<float>(v);
}

inline uint8_t encode_u8(float v) {
  if (std::isnan(v)) return NAN_U8;
  long r = lroundf(v);
  if (r < 0) r = 0;
  if (r > 254) r = 254;
  return static_cast<uint8_t>(r);
}

inline float decode_u8(uint8_t v) {
  return v == NAN_U8 ? NAN : static_cast<float>(v);
}

inline uint8_t proto_cond_code(const char *c) {
  if (c == nullptr) return 255;
  if (strcmp(c, "sunny") == 0) return 0;
  if (strcmp(c, "partlycloudy") == 0) return 1;
  if (strcmp(c, "cloudy") == 0) return 2;
  if (strcmp(c, "rainy") == 0) return 3;
  if (strcmp(c, "snowy") == 0) return 4;
  if (strcmp(c, "pouring") == 0) return 5;
  if (strcmp(c, "lightning") == 0) return 6;
  if (strcmp(c, "clear-night") == 0) return 7;
  if (strcmp(c, "night-partlycloudy") == 0) return 8;
  if (strcmp(c, "fog") == 0) return 9;
  if (strcmp(c, "hail") == 0) return 10;
  if (strcmp(c, "lightning-rainy") == 0) return 11;
  if (strcmp(c, "snowy-rainy") == 0) return 12;
  if (strcmp(c, "windy") == 0) return 13;
  if (strcmp(c, "windy-variant") == 0) return 14;
  return 255;
}
