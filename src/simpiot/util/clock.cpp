#include "clock.h"

#include <Arduino.h>
#include <time.h>

#include "../config.h"

namespace simpiot {

namespace {
// Antes disso o relógio ainda está na data de fábrica (1970).
constexpr time_t VALID_AFTER = 1704067200;  // 2024-01-01T00:00:00Z
}

void Clock::begin() {
  if (_started) return;
  configTime(0, 0, _server ? _server : SIMPIOT_NTP_SERVER);
  _started = true;
}

bool Clock::synced() const {
  return time(nullptr) > VALID_AFTER;
}

bool Clock::isoNow(char* out, size_t cap) const {
  if (!out || cap < 21) return false;
  out[0] = '\0';
  if (!synced()) return false;
  time_t now = time(nullptr);
  struct tm utc;
  gmtime_r(&now, &utc);
  return strftime(out, cap, "%Y-%m-%dT%H:%M:%SZ", &utc) > 0;
}

}  // namespace simpiot
