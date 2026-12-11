#pragma once

// Tipos do protocolo do SimpIoT. Sem Arduino.h: esta pasta compila e roda
// nos testes do PC (pio test -e native).

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include <ArduinoJson.h>

#include "../config.h"

namespace simpiot {

// Tamanhos dos campos de texto (com o terminador).
constexpr size_t SENSOR_LEN  = 32;
constexpr size_t NODE_ID_LEN = 40;
constexpr size_t DATE_LEN    = 21;  // "2026-05-13T09:49:00Z" + '\0'
// O msgId da plataforma tem 22 caracteres (o id da requisição em base64url).
// O formato antigo tinha 86 (dois UUIDs e a data) e ainda pode chegar em
// comandos entregues antes da troca. Cortado, o ACK não acha o comando.
constexpr size_t MSG_ID_LEN  = 128;
constexpr size_t TEXT_LEN    = 96;

// Copia com corte e terminador garantido. nullptr vira texto vazio.
inline void copyText(char* dst, size_t cap, const char* src) {
  if (cap == 0) return;
  if (!src) { dst[0] = '\0'; return; }
  strncpy(dst, src, cap - 1);
  dst[cap - 1] = '\0';
}

enum class DeviceType : uint8_t { Self, Gateway };

// Estados aceitos em {mqttClientId}/telemetry/state. ONLINE e OFFLINE são
// gerados pela plataforma; o firmware só os declara se quiser.
enum class DeviceState : uint8_t { Online, Offline, Measuring, Error, Maintenance };

const char* deviceTypeName(DeviceType type);
const char* deviceStateName(DeviceState state);

// Uma leitura de sensor. `sensor` é a key da categoria no modelo de dispositivo.
struct Reading {
  char sensor[SENSOR_LEN] = "";
  char nodeId[NODE_ID_LEN] = "";      // só gateway
  char dtMeasure[DATE_LEN] = "";      // vazio: a plataforma usa a hora de chegada
  int ch = 1;
  float value = 0;
};

// Lote de leituras com capacidade fixa (sem alocação por leitura). Cheio, a
// leitura mais antiga dá lugar à nova.
class MeasureBatch {
 public:
  // Devolve false quando precisou descartar a leitura mais antiga.
  bool push(const Reading& reading) {
    bool dropped = false;
    if (_count == SIMPIOT_BATCH_CAPACITY) {
      _head = (_head + 1) % SIMPIOT_BATCH_CAPACITY;
      _count--;
      dropped = true;
    }
    _items[(_head + _count) % SIMPIOT_BATCH_CAPACITY] = reading;
    _count++;
    return !dropped;
  }
  size_t size() const { return _count; }
  bool empty() const { return _count == 0; }
  const Reading& at(size_t i) const { return _items[(_head + i) % SIMPIOT_BATCH_CAPACITY]; }
  void clear() { _head = 0; _count = 0; }
  // Remove as n leituras mais antigas (as que já foram enviadas).
  void dropFront(size_t n) {
    if (n >= _count) { clear(); return; }
    _head = (_head + n) % SIMPIOT_BATCH_CAPACITY;
    _count -= n;
  }

 private:
  Reading _items[SIMPIOT_BATCH_CAPACITY];
  size_t _head = 0;
  size_t _count = 0;
};

// Campos opcionais do estado. Os valores negativos/vazios ficam de fora.
struct StateExtras {
  int battery = -1;                  // 0 a 100
  int signal = 0;                    // dBm (negativo); 0 = não informado
  const char* firmware = nullptr;
};

struct StateReport {
  DeviceState state = DeviceState::Online;
  char nodeId[NODE_ID_LEN] = "";      // só gateway
  char dtState[DATE_LEN] = "";
  int battery = -1;
  int signal = 0;
  char firmware[SENSOR_LEN] = "";
};

struct Ack {
  char msgId[MSG_ID_LEN] = "";
  char nodeId[NODE_ID_LEN] = "";      // vazio vira null
  bool success = true;
  char message[TEXT_LEN] = "";
  char error[TEXT_LEN] = "";          // vazio vira null
};

// Comando recebido em {mqttClientId}/cmd, já lido.
class IncomingCommand {
 public:
  const char* msgId() const { return _doc["header"]["msgId"] | ""; }
  const char* name() const { return _doc["header"]["cmd"] | ""; }
  size_t routeSize() const { return _doc["header"]["route"].size(); }
  const char* routeAt(size_t i) const { return _doc["header"]["route"][i] | ""; }
  JsonObjectConst params() const { return _doc["command"]; }

 private:
  friend bool decodeCommand(const char* json, size_t len, IncomingCommand& out);
  JsonDocument _doc;
};

}  // namespace simpiot
