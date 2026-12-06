#include "mqtt_manager.h"

MqttManager::MqttManager(IStorage* storage) : storage(storage) {}

void MqttManager::begin() {
  String id = storage->get("mqtt_client_id");
  String secret = storage->get("mqtt_client_secret");

  if (id.length() > 0) clientId = id;
  if (secret.length() > 0) clientSecret = secret;

  // TODO: conectar ao broker BrokerUrl
}

void MqttManager::setCredentials(const String& id, const String& secret) {
  clientId = id;
  clientSecret = secret;
  storage->save("mqtt_client_id", id);
  storage->save("mqtt_client_secret", secret);
}

bool MqttManager::connected() const {
  // TODO: retornar estado real da conexão MQTT
  return false;
}

void MqttManager::send(const String& topic, const String& payload) {
  // TODO: publicar no broker
}

void MqttManager::subscribe(const String& topic, std::function<void(const String&)> callback) {
  // TODO: registrar subscription no broker
}

String MqttManager::getClientId() const {
  return clientId;
}

String MqttManager::getClientSecret() const {
  return clientSecret;
}
