#pragma once

#include <stdint.h>

namespace simpiot {

// Eventos para a aplicação mostrar o que está acontecendo (OLED, LED...).
// A biblioteca não desenha nada: só avisa por onStatus().
enum class Event : uint8_t {
  NoWifiCredentials,
  WifiConnecting,
  WifiUp,
  WifiDown,
  WaitingClock,        // TLS verificado esperando o NTP
  TimeSynced,
  MqttConnecting,
  Connected,           // pronto para medir e receber comandos
  Disconnected,
  AuthRejected,        // credencial recusada; não tenta de novo
  MeasurementsSent,
  MeasurementDropped,  // lote cheio: a leitura mais antiga saiu
};

const char* eventName(Event event);

}  // namespace simpiot
