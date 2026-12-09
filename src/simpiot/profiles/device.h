#pragma once

#include <Arduino.h>

#include <functional>
#include <mutex>

#include "../channel/channel.h"
#include "../config.h"
#include "../connection/connection.h"
#include "../storage/storage.h"
#include "../util/clock.h"
#include "../util/log.h"
#include "../util/recent_acks.h"
#include "command.h"
#include "events.h"

namespace simpiot {

using StatusHandler = std::function<void(Event)>;

// Base dos perfis (self, gateway e, depois, node). Junta storage, rede,
// canal e relógio, e cuida do que é comum: credenciais, comandos com ACK,
// estado e o lote de medições. Não sabe qual implementação recebeu.
//
// Chame begin() no setup() e loop() a cada volta do loop(). Nada aqui
// espera a rede; as chamadas são seguras com o dispositivo desconectado.
//
// Tasks: measure() pode ser chamado de qualquer task do FreeRTOS (o lote é
// protegido por mutex). O resto, inclusive os handlers de comando e o
// onStatus, roda na task que chama loop(); a exceção é o evento
// MeasurementDropped, que sai na task que chamou measure().
class Device {
 public:
  Device(Storage& storage, Connection& connection, Channel& channel, Clock& clock);
  virtual ~Device() = default;

  bool begin();
  void loop();

  // Credenciais do painel. persist = true grava no storage para os próximos
  // boots (útil quando vêm de uma tela de configuração).
  void setCredentials(const char* clientId, const char* secret, bool persist = true);

  void onCommand(const char* name, CommandHandler handler);
  void onStatus(StatusHandler handler) { _onStatus = handler; }

  // Intervalo mínimo entre envios de medição. Precisa ser >= ao do plano,
  // senão o broker confirma e descarta. Padrão: 60 s (plano gratuito).
  void setMinInterval(uint32_t ms) { _minIntervalMs = ms; }
  void setLogger(Print& out, LogLevel level = LogLevel::Info) { Log::setOutput(&out, level); }

  // A cada conexão (e reconexão) com o broker, publica o estado atual: ONLINE
  // ou o último declarado com setState(). Sem isso, um aparelho que só mede
  // sob comando nunca aparece ligado na plataforma. Padrão: ligado.
  void setAnnounceOnConnect(bool enabled) { _announceOnConnect = enabled; }

  // Responde um comando adiado com Command::defer().
  bool ack(const char* msgId, bool success, const char* message = "", const char* error = nullptr,
           const char* nodeId = nullptr);

  // Apaga credenciais e Wi-Fi do storage. Reinicie o dispositivo depois.
  bool factoryReset();

  bool connected() const { return _channel.state() == ChannelState::Connected; }
  size_t pendingMeasurements() const {
    std::lock_guard<std::mutex> guard(_batchLock);
    return _batch.size();
  }
  Storage& storage() { return _storage; }

 protected:
  virtual DeviceType type() const = 0;
  // Ganchos para os perfis ajustarem o comando antes do handler (o gateway
  // preenche o nodeId de destino).
  virtual void prepare(Command&) {}

  bool enqueue(Reading& reading);
  bool publishState(StateReport& report);

 private:
  friend class Command;
  void respond(const Ack& ack);
  void dispatch(IncomingCommand& in);
  void flushMeasurements();
  void trackConnection();
  void emit(Event event);

  Storage& _storage;
  Connection& _connection;
  Channel& _channel;
  Clock& _clock;

  String _clientId;
  String _secret;
  bool _persistPending = false;
  bool _begun = false;

  struct Route {
    String name;
    CommandHandler handler;
  };
  static constexpr size_t MAX_COMMANDS = 16;
  Route _routes[MAX_COMMANDS];
  size_t _routeCount = 0;

  StatusHandler _onStatus;
  RecentAcks _acks;
  MeasureBatch _batch;
  mutable std::mutex _batchLock;
  StateReport _lastState;            // último estado declarado (ONLINE até o primeiro setState)
  bool _hasPendingState = false;     // declarado sem conexão; sai ao conectar
  bool _announceOnConnect = true;
  bool _announcePending = false;

  uint32_t _minIntervalMs = SIMPIOT_DEFAULT_MIN_INTERVAL_MS;
  uint32_t _lastSentMs = 0;
  bool _everSent = false;

  NetState _lastNet = NetState::NoCredentials;
  ChannelState _lastChannel = ChannelState::Idle;
  bool _clockStarted = false;
  bool _timeSynced = false;
};

}  // namespace simpiot
