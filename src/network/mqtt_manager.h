#ifndef MQTT_MANAGER_H
#define MQTT_MANAGER_H

#include <SimpIoT.h>
#include "utils/storage.h"

class MqttManager : public MqttHandler {
  public:
    explicit MqttManager(IStorage* storage);

    void begin();

    bool connected() const override;
    void send(const String& topic, const String& payload) override;
    void subscribe(const String& topic, std::function<void(const String&)> callback) override;
    void setCredentials(const String& clientId, const String& clientSecret) override;

    String getClientId() const;
    String getClientSecret() const;

  private:
    static constexpr const char* BrokerUrl = "wss://mqtt.simpiot.com.br";

    IStorage* storage;
    String clientId;
    String clientSecret;
};

#endif // MQTT_MANAGER_H
