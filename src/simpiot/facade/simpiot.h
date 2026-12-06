#pragma once

#include <functional>

#include "../channel/mqtt_channel.h"
#include "../connection/wifi_connection.h"
#include "../profiles/self_device.h"
#include "../storage/nvs_storage.h"
#include "../util/clock.h"

namespace simpiot {

// Peças padrão: NVS, Wi-Fi, MQTT e NTP. Vem antes de SelfDevice na herança
// para que estes membros já existam quando o Device receber as referências.
struct SimpIoTDefaults {
  NvsStorage defaultStorage;
  WiFiConnection defaultWifi{defaultStorage};
  MqttChannel defaultMqtt;
  Clock defaultClock;
};

}  // namespace simpiot

// Dispositivo self pronto para usar:
//
//   SimpIoT iot("MQTT_CLIENT_ID", "MQTT_SECRET");
//   iot.begin("MinhaRede", "senhaWifi");   // no setup()
//   iot.loop();                            // no loop()
//
// Para trocar storage, rede ou canal, monte um simpiot::SelfDevice à mão
// (veja o exemplo CustomStorage).
class SimpIoT : private simpiot::SimpIoTDefaults, public simpiot::SelfDevice {
 public:
  // Credenciais lidas do storage (gravadas antes por setCredentials).
  SimpIoT();
  // Credenciais do painel no código. Não são gravadas na flash: o código já
  // as traz a cada boot.
  SimpIoT(const char* clientId, const char* secret);

  // Wi-Fi lido do storage.
  bool begin();
  // Wi-Fi no código (não é gravado na flash).
  bool begin(const char* ssid, const char* password);

  // Troca o Wi-Fi em tempo de execução e grava para os próximos boots.
  void setWifi(const char* ssid, const char* password) { defaultWifi.setCredentials(ssid, password, true); }
  void setHost(const char* host, uint16_t port = SIMPIOT_DEFAULT_PORT) { defaultMqtt.setHost(host, port); }
  void setTls(simpiot::TlsMode mode) { defaultMqtt.setTls(mode); }
  void setHostname(const char* hostname) { defaultWifi.setHostname(hostname); }

  // Roda `fn` agora e depois a cada `ms`. Chame dentro do loop(). Cada
  // intervalo diferente tem o próprio relógio (até 8).
  void every(uint32_t ms, std::function<void()> fn);

  PubSubClient& mqtt() { return defaultMqtt.raw(); }

 private:
  struct Timer {
    uint32_t interval = 0;
    uint32_t last = 0;
  };
  static constexpr size_t MAX_TIMERS = 8;
  Timer _timers[MAX_TIMERS];
  size_t _timerCount = 0;
};
