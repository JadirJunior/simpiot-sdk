#include "wifi_manager.h"

WiFiManager::WiFiManager(const WiFiConfig& config, IStorage* storage)
    : config(config), storage(storage) {}

void WiFiManager::loadCredentialsFromStorage() {
  if (!storage) return;

  String ssid = storage->get("wifi_ssid");
  String password = storage->get("wifi_password");
  String ssidAP = storage->get("wifi_ssid_ap");
  String passwordAP = storage->get("wifi_password_ap");

  if (ssid.length() > 0) config.ssid = ssid;
  if (password.length() > 0) config.password = password;
  if (ssidAP.length() > 0) config.ssidAP = ssidAP;
  if (passwordAP.length() > 0) config.passwordAP = passwordAP;
}

bool WiFiManager::saveCredentials(const String& ssid, const String& password,
                                  const String& ssidAP, const String& passwordAP) {
  if (!storage) return false;

  bool ok = storage->save("wifi_ssid", ssid);
  ok &= storage->save("wifi_password", password);
  if (ssidAP.length() > 0) ok &= storage->save("wifi_ssid_ap", ssidAP);
  if (passwordAP.length() > 0) ok &= storage->save("wifi_password_ap", passwordAP);
  return ok;
}

bool WiFiManager::connect() {
  loadCredentialsFromStorage();

  switch (config.mode) {
    case WiFiMode::STATION:
      return connectStation();
    case WiFiMode::ACCESS_POINT:
      return startAccessPoint();
    case WiFiMode::STATION_WITH_AP_FALLBACK:
      if (connectStation()) return true;
      config.mode = WiFiMode::ACCESS_POINT;
      return startAccessPoint();
    default:
      return false;
  }
}

bool WiFiManager::connectStation(unsigned long timeoutMs) {
  if (!hasStationCredentials()) return false;

  if (timeoutMs == 0) timeoutMs = config.stationTimeoutMs;

  WiFi.mode(WIFI_STA);
  WiFi.begin(config.ssid.c_str(), config.password.c_str());

  const unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED) {
    if (timeoutMs > 0 && (millis() - start) >= timeoutMs) {
      WiFi.disconnect(true);
      return false;
    }
    delay(config.retryDelayMs);
  }

  return true;
}

bool WiFiManager::startAccessPoint() {
  if (!hasAccessPointCredentials()) return false;

  WiFi.mode(WIFI_AP);
  return WiFi.softAP(config.ssidAP.c_str(), config.passwordAP.c_str());
}

bool WiFiManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

bool WiFiManager::isAccessPointActive() const {
  return WiFi.getMode() == WIFI_AP || WiFi.getMode() == WIFI_AP_STA;
}

String WiFiManager::getIPAddress() const {
  switch (config.mode) {
    case WiFiMode::STATION:
    case WiFiMode::STATION_WITH_AP_FALLBACK:
      return WiFi.localIP().toString();
    case WiFiMode::ACCESS_POINT:
      return WiFi.softAPIP().toString();
    default:
      return String("");
  }
}

String WiFiManager::getCurrentSSID() const {
  switch (config.mode) {
    case WiFiMode::STATION:
    case WiFiMode::STATION_WITH_AP_FALLBACK:
      return config.ssid;
    case WiFiMode::ACCESS_POINT:
      return config.ssidAP;
    default:
      return String("");
  }
}

void WiFiManager::setConfig(const WiFiConfig& newConfig) {
  config = newConfig;
}

const WiFiConfig& WiFiManager::getConfig() const {
  return config;
}

bool WiFiManager::hasStationCredentials() const {
  return config.ssid.length() > 0;
}

bool WiFiManager::hasAccessPointCredentials() const {
  return config.ssidAP.length() > 0;
}
