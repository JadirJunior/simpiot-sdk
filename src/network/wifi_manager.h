#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <WiFi.h>
#include <SimpIoT.h>
#include "utils/storage.h"

class WiFiManager {
  public:
    WiFiManager(const WiFiConfig& config, IStorage* storage = nullptr);

    bool connect();
    bool connectStation(unsigned long timeoutMs = 0);
    bool startAccessPoint();
    bool saveCredentials(const String& ssid, const String& password,
                         const String& ssidAP = "", const String& passwordAP = "");

    bool isConnected() const;
    bool isAccessPointActive() const;

    String getIPAddress() const;
    String getCurrentSSID() const;

    void setConfig(const WiFiConfig& newConfig);
    const WiFiConfig& getConfig() const;

  private:
    bool hasStationCredentials() const;
    bool hasAccessPointCredentials() const;
    void loadCredentialsFromStorage();

    WiFiConfig config;
    IStorage* storage;
};

#endif // WIFI_MANAGER_H
