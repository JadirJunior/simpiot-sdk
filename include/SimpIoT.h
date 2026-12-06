#ifndef SIMPIOT_H
#define SIMPIOT_H

#include <Arduino.h>

enum class Role {
  GATEWAY,
  NODE,
  STANDALONE
};

enum class WiFiMode {
  STATION,
  ACCESS_POINT,
  STATION_WITH_AP_FALLBACK
};

enum class StorageType {
  NVS,
  LITTLEFS,
  SPIFFS
};

struct WiFiConfig {
  WiFiMode mode = WiFiMode::STATION;
  String ssid;
  String password;
  String ssidAP;
  String passwordAP;
  unsigned long stationTimeoutMs = 15000;
  unsigned long retryDelayMs = 500;
};

struct SimpIoTOptions {
  Role role = Role::STANDALONE;
  WiFiConfig wifi;
  StorageType storage = StorageType::NVS;
};


class MqttHandler {
  public:
    virtual bool connected() const = 0;
    virtual void send(const String& topic, const String& payload) = 0;
    virtual void subscribe(const String& topic, std::function<void(const String&)> callback) = 0;
    virtual void setCredentials(const String& clientId, const String& clientSecret) = 0;
    virtual ~MqttHandler() = default;
};



class SimpIoTSDK {
  public:
    explicit SimpIoTSDK(const SimpIoTOptions& options);
    void begin();
    MqttHandler& mqtt();
};

#endif // SIMPIOT_H
