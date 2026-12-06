#pragma once

#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClientSecure.h>

#include "../config.h"
#include "channel.h"

namespace simpiot {

enum class TlsMode : uint8_t {
  Verified,  // confere o certificado do broker com a ISRG Root X1 (padrão)
  Insecure,  // cifra, mas não confere quem está do outro lado
};

// MQTT sobre TLS com PubSubClient. Usuário e client ID = mqttClientId;
// senha = secret. Sem LWT e sem ONLINE automático: a plataforma gera
// ONLINE/OFFLINE. O PubSubClient só publica em QoS 0; a assinatura do /cmd
// é em QoS 1.
class MqttChannel : public Channel {
 public:
  MqttChannel();

  void setHost(const char* host, uint16_t port = SIMPIOT_DEFAULT_PORT);
  void setTls(TlsMode mode) { _tls = mode; }
  // Saída de emergência: o cliente MQTT cru, para quem precisa de algo fora
  // do protocolo. Não publique nos tópicos do SimpIoT por aqui.
  PubSubClient& raw() { return _mqtt; }

  void begin(const char* clientId, const char* secret) override;
  void loop(bool networkUp, bool clockSynced) override;
  ChannelState state() const override { return _state; }

  bool sendMeasurements(const MeasureBatch& batch, DeviceType type, size_t& consumed) override;
  bool sendStates(const StateReport* reports, size_t count, DeviceType type) override;
  bool sendAck(const Ack& ack) override;
  void onCommand(CommandSink sink) override { _sink = sink; }

 private:
  void tryConnect();
  void handleMessage(char* topic, uint8_t* payload, unsigned int length);
  bool publish(const String& topic, size_t length);

  WiFiClientSecure _net;
  PubSubClient _mqtt;
  CommandSink _sink;

  String _host = SIMPIOT_DEFAULT_HOST;
  uint16_t _port = SIMPIOT_DEFAULT_PORT;
  TlsMode _tls = TlsMode::Verified;

  String _clientId;
  String _secret;
  String _topicMeasure, _topicState, _topicCmd, _topicAck;

  ChannelState _state = ChannelState::Idle;
  uint32_t _retryDelayMs = 0;
  uint32_t _stamp = 0;
  bool _clockWarned = false;

  char _out[SIMPIOT_MQTT_BUFFER];
};

}  // namespace simpiot
