#include "simpiot.h"

using namespace simpiot;

SimpIoT::SimpIoT() : SelfDevice(defaultStorage, defaultWifi, defaultMqtt, defaultClock) {}

SimpIoT::SimpIoT(const char* clientId, const char* secret) : SimpIoT() {
  setCredentials(clientId, secret, false);
}

bool SimpIoT::begin() {
  return SelfDevice::begin();
}

bool SimpIoT::begin(const char* ssid, const char* password) {
  defaultWifi.setCredentials(ssid, password, false);
  return SelfDevice::begin();
}

void SimpIoT::every(uint32_t ms, std::function<void()> fn) {
  if (!fn) return;
  const uint32_t now = millis();

  for (size_t i = 0; i < _timerCount; i++) {
    Timer& t = _timers[i];
    if (t.interval != ms) continue;
    if (now - t.last >= ms) {
      t.last = now;
      fn();
    }
    return;
  }

  if (_timerCount == MAX_TIMERS) {
    Log::error("every(): limite de %u intervalos diferentes", (unsigned)MAX_TIMERS);
    return;
  }
  _timers[_timerCount].interval = ms;
  _timers[_timerCount].last = now;
  _timerCount++;
  fn();
}
