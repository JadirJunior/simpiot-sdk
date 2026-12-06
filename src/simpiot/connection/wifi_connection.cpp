#include "wifi_connection.h"

#include <WiFi.h>

#include "../keys.h"
#include "../util/log.h"

namespace simpiot {

namespace {
constexpr uint32_t RETRY_MIN_MS = 2000;
constexpr uint32_t RETRY_MAX_MS = 60000;
}

void WiFiConnection::setCredentials(const char* ssid, const char* password, bool persist) {
  _ssid = ssid ? ssid : "";
  _password = password ? password : "";
  // Antes do begin() o storage ainda não foi aberto: grava no begin().
  _persistPending = persist;
  if (_started) {
    persistIfPending();
    _retryDelayMs = RETRY_MIN_MS;
    startAttempt();
  }
}

void WiFiConnection::persistIfPending() {
  if (!_persistPending) return;
  _storage.put(keys::WIFI_SSID, _ssid);
  _storage.put(keys::WIFI_PASS, _password);
  _persistPending = false;
}

void WiFiConnection::begin() {
  persistIfPending();
  if (_ssid.isEmpty()) {
    _ssid = _storage.get(keys::WIFI_SSID);
    _password = _storage.get(keys::WIFI_PASS);
  }
  _started = true;

  // Mantém o AP se a aplicação já tiver ligado um (portal de configuração).
  if (!(WiFi.getMode() & WIFI_MODE_STA)) WiFi.mode(WIFI_STA);
  if (_hostname) WiFi.setHostname(_hostname);
  // A reconexão é feita aqui, com espera crescente; a automática do core
  // tentaria em paralelo e embaralharia os estados.
  WiFi.setAutoReconnect(false);

  if (_ssid.isEmpty()) {
    _state = NetState::NoCredentials;
    Log::warn("Wi-Fi sem rede configurada: chame begin(ssid, senha) ou grave wifi_ssid no storage");
    return;
  }
  _retryDelayMs = RETRY_MIN_MS;
  startAttempt();
}

void WiFiConnection::startAttempt() {
  if (_ssid.isEmpty()) {
    _state = NetState::NoCredentials;
    return;
  }
  // A aplicação já conectou nesta rede (por exemplo, para decidir entre
  // portal e uso normal no boot): aproveita, sem derrubar a conexão.
  if (WiFi.status() == WL_CONNECTED && WiFi.SSID() == _ssid) {
    _state = NetState::Up;
    _retryDelayMs = RETRY_MIN_MS;
    Log::info("Wi-Fi já conectado em \"%s\", IP %s", _ssid.c_str(),
              WiFi.localIP().toString().c_str());
    return;
  }
  Log::info("Conectando ao Wi-Fi \"%s\"...", _ssid.c_str());
  WiFi.disconnect(false, false);
  WiFi.begin(_ssid.c_str(), _password.c_str());
  _state = NetState::Connecting;
  _stamp = millis();
}

void WiFiConnection::scheduleRetry() {
  _state = NetState::Down;
  _stamp = millis();
  Log::warn("Wi-Fi indisponível; nova tentativa em %lu s", (unsigned long)(_retryDelayMs / 1000));
}

void WiFiConnection::loop() {
  if (!_started) return;
  const bool connected = WiFi.status() == WL_CONNECTED;
  const uint32_t now = millis();

  switch (_state) {
    case NetState::NoCredentials:
      break;

    case NetState::Connecting:
      if (connected) {
        _state = NetState::Up;
        _retryDelayMs = RETRY_MIN_MS;
        Log::info("Wi-Fi conectado, IP %s", WiFi.localIP().toString().c_str());
      } else if (now - _stamp >= _attemptTimeoutMs) {
        Log::warn("Wi-Fi \"%s\" não respondeu em %lu s (confira nome e senha da rede)",
                  _ssid.c_str(), (unsigned long)(_attemptTimeoutMs / 1000));
        WiFi.disconnect(false, false);
        scheduleRetry();
      }
      break;

    case NetState::Up:
      if (!connected) {
        Log::warn("Wi-Fi caiu");
        _retryDelayMs = RETRY_MIN_MS;
        scheduleRetry();
      }
      break;

    case NetState::Down:
      if (now - _stamp >= _retryDelayMs) {
        _retryDelayMs = min(_retryDelayMs * 2, RETRY_MAX_MS);
        startAttempt();
      }
      break;
  }
}

}  // namespace simpiot
