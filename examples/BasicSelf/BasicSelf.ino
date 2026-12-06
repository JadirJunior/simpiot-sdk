// SimpIoT — exemplo básico de dispositivo self.
//
// Mede a temperatura interna do chip a cada 10 s e atende dois comandos:
//   ligar_led   { "on": true }      acende ou apaga o LED da placa
//   intervalo   { "segundos": 30 }  muda o intervalo de leitura
//
// 1. No painel, cadastre o dispositivo com um sensor de key "temperature"
//    e copie o mqttClientId e o secret.
// 2. Copie secrets.h.example para secrets.h e preencha.
// 3. Grave e abra o monitor serial em 115200.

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

#ifndef LED_BUILTIN
#define LED_BUILTIN 2
#endif

SimpIoT iot(MQTT_CLIENT_ID, MQTT_SECRET);
uint32_t intervaloMs = 10000;

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);

  iot.setLogger(Serial);

  iot.onCommand("ligar_led", [](SimpIoTCommand& cmd) {
    bool on = cmd.getBool("on", true);
    digitalWrite(LED_BUILTIN, on ? HIGH : LOW);
    cmd.ok(on ? "LED aceso" : "LED apagado");
  });

  iot.onCommand("intervalo", [](SimpIoTCommand& cmd) {
    int segundos = cmd.getInt("segundos", 0);
    if (segundos < 1) {
      cmd.fail("informe \"segundos\" maior que zero", "INVALID_PARAM");
      return;
    }
    intervaloMs = segundos * 1000UL;
    cmd.ok("Intervalo alterado");
  });

  iot.begin(WIFI_SSID, WIFI_PASSWORD);
}

void loop() {
  iot.loop();

  // Troque pela leitura do seu sensor. As leituras se acumulam e são
  // enviadas juntas, no máximo uma vez por minuto (limite do plano).
  iot.every(intervaloMs, [] {
    iot.measure("temperature", temperatureRead());
  });
}
