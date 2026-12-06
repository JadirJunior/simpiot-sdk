#pragma once

#include <Arduino.h>

#include "../storage/storage.h"
#include "connection.h"

namespace simpiot {

// Wi-Fi em modo estação. As credenciais vêm de setCredentials() ou do
// storage (wifi_ssid / wifi_pass); o storage precisa estar iniciado antes do
// begin() (o Device faz isso). Cada tentativa tem um prazo; se falhar,
// a próxima espera o dobro da anterior, até 1 minuto.
class WiFiConnection : public Connection {
 public:
  explicit WiFiConnection(Storage& storage) : _storage(storage) {}

  // Usa estas credenciais e grava no storage para os próximos boots.
  void setCredentials(const char* ssid, const char* password, bool persist = true);
  void setHostname(const char* hostname) { _hostname = hostname; }
  void setAttemptTimeout(uint32_t ms) { _attemptTimeoutMs = ms; }

  void begin() override;
  void loop() override;
  NetState state() const override { return _state; }

 private:
  void startAttempt();
  void scheduleRetry();
  void persistIfPending();

  Storage& _storage;
  String _ssid;
  String _password;
  const char* _hostname = nullptr;

  NetState _state = NetState::NoCredentials;
  uint32_t _attemptTimeoutMs = 15000;
  uint32_t _retryDelayMs = 0;
  uint32_t _stamp = 0;  // início da tentativa ou da espera
  bool _started = false;
  bool _persistPending = false;
};

}  // namespace simpiot
