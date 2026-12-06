// SimpIoT — montando as peças à mão.
//
// Em vez da classe SimpIoT (NVS + Wi-Fi + MQTT prontos), este exemplo escolhe
// cada peça: guarda as credenciais na LittleFS, aponta o broker por variável
// e mostra os eventos de conexão. As credenciais ficam gravadas: nos próximos
// boots, o dispositivo conecta mesmo sem o secrets.h.

#include <SimpIoT.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#warning "Crie o secrets.h a partir do secrets.h.example"
#define WIFI_SSID "MinhaRede"
#define WIFI_PASSWORD "senhaDaRede"
#define MQTT_CLIENT_ID "seu-mqtt-client-id"
#define MQTT_SECRET "seu-secret"
#endif

using namespace simpiot;

LittleFsStorage storage;
WiFiConnection wifi(storage);
MqttChannel mqtt;
Clock clock_;
SelfDevice device(storage, wifi, mqtt, clock_);

void setup() {
  Serial.begin(115200);
  Log::setOutput(&Serial, LogLevel::Debug);

  // Gravados no storage (persist = true): valem para os próximos boots.
  wifi.setCredentials(WIFI_SSID, WIFI_PASSWORD);
  device.setCredentials(MQTT_CLIENT_ID, MQTT_SECRET);

  mqtt.setTls(TlsMode::Verified);
  device.setMinInterval(60000);

  device.onStatus([](Event e) {
    Serial.printf("Evento: %s\n", eventName(e));
    if (e == Event::Connected) device.setState(DeviceState::Measuring);
  });

  device.onCommand("reset_credenciais", [](Command& cmd) {
    cmd.ok("Credenciais apagadas; reiniciando");
    device.factoryReset();
    delay(500);
    ESP.restart();
  });

  device.begin();
}

void loop() {
  device.loop();

  static uint32_t last = 0;
  if (millis() - last >= 15000) {
    last = millis();
    device.measure("temperature", temperatureRead());
  }
}
