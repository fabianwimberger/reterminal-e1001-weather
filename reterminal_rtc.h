#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>
#include <sys/time.h>
#include <esp_attr.h>
#include <esp_wifi.h>
#include "reterminal_espnow_proto.h"

static constexpr uint32_t RTC_STATE_MAGIC = 0x52544534;

struct RtcWeatherState {
  uint32_t magic;
  bool valid;
  uint8_t espnow_channel;
  uint8_t espnow_miss_count;
  int8_t last_rssi;
  float outdoor_temp;
  float outdoor_hum;
  float indoor_upper_temp;
  float indoor_lower_temp;
  float wifi_quality_pct;
  float battery_pct;
  char d_day[5][5];
  uint8_t d_cond[5];
  float d_hi[5];
  float d_lo[5];
  char h_time[12][6];
  uint8_t h_cond[12];
  float h_temp[12];
  float h_prec[12];
  float h_wind[12];
  uint32_t last_sync_ms;
  uint32_t last_clock_ms;
};

inline RTC_DATA_ATTR RtcWeatherState rtc_state;

inline void rtc_state_init() {
  if (rtc_state.magic == RTC_STATE_MAGIC) {
    return;
  }
  memset(&rtc_state, 0, sizeof(rtc_state));
  rtc_state.magic = RTC_STATE_MAGIC;
  rtc_state.valid = false;
  rtc_state.espnow_channel = 1;
  rtc_state.last_rssi = -60;
  rtc_state.outdoor_temp = NAN;
  rtc_state.outdoor_hum = NAN;
  rtc_state.indoor_upper_temp = NAN;
  rtc_state.indoor_lower_temp = NAN;
  rtc_state.wifi_quality_pct = NAN;
  rtc_state.battery_pct = NAN;
  for (int i = 0; i < 5; i++) {
    rtc_state.d_cond[i] = 255;
    rtc_state.d_hi[i] = NAN;
    rtc_state.d_lo[i] = NAN;
  }
  for (int i = 0; i < 12; i++) {
    rtc_state.h_cond[i] = 255;
    rtc_state.h_temp[i] = NAN;
    rtc_state.h_prec[i] = NAN;
    rtc_state.h_wind[i] = NAN;
  }
}

inline uint8_t reterminal_cond_code(const char *c) {
  return proto_cond_code(c);
}
