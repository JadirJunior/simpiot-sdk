#include "device.h"

#include "../keys.h"

namespace simpiot {

const char* eventName(Event event) {
  switch (event) {
    case Event::NoWifiCredentials:  return "NoWifiCredentials";
    case Event::WifiConnecting:     return "WifiConnecting";
    case Event::WifiUp:             return "WifiUp";
    case Event::WifiDown:           return "WifiDown";
    case Event::WaitingClock:       return "WaitingClock";
    case Event::TimeSynced:         return "TimeSynced";
    case Event::MqttConnecting:     return "MqttConnecting";
    case Event::Connected:          return "Connected";
    case Event::Disconnected:       return "Disconnected";
    case Event::AuthRejected:       return "AuthRejected";
    case Event::MeasurementsSent:   return "MeasurementsSent";
    case Event::MeasurementDropped: return "MeasurementDropped";
  }
  return "?";
}

// ---------- Command ----------

void Command::ok(const char* message) {
  if (_answered) return;
  _answered = true;
  Ack ack;
  copyText(ack.msgId, sizeof(ack.msgId), msgId());
  copyText(ack.nodeId, sizeof(ack.nodeId), _nodeId);
  ack.success = true;
  copyText(ack.message, sizeof(ack.message), message);
  _device.respond(ack);
}

void Command::fail(const char* message, const char* error) {
  if (_answered) return;
  _answered = true;
  Ack ack;
  copyText(ack.msgId, sizeof(ack.msgId), msgId());
  copyText(ack.nodeId, sizeof(ack.nodeId), _nodeId);
  ack.success = false;
  copyText(ack.message, sizeof(ack.message), message);
  copyText(ack.error, sizeof(ack.error), error);
  _device.respond(ack);
}

// ---------- Device ----------

Device::Device(Storage& storage, Connection& connection, Channel& channel, Clock& clock)
    : _storage(storage), _connection(connection), _channel(channel), _clock(clock) {}

void Device::setCredentials(const char* clientId, const char* secret, bool persist) {
  _clientId = clientId ? clientId : "";
  _secret = secret ? secret : "";
  _persistPending = persist;
  if (_begun) {
    if (_persistPending) {
      _storage.put(keys::MQTT_ID, _clientId);
      _storage.put(keys::MQTT_SECRET, _secret);
      _persistPending = false;
    }
    _channel.begin(_clientId.c_str(), _secret.c_str());
  }
}

bool Device::begin() {
  Log::info("SimpIoT SDK %s", SIMPIOT_VERSION);

  if (!_storage.begin()) {
    Log::error("Storage não iniciou; credenciais não serão lidas nem gravadas");
  }

  if (_persistPending) {
    _storage.put(keys::MQTT_ID, _clientId);
    _storage.put(keys::MQTT_SECRET, _secret);
    _persistPending = false;
  } else if (_clientId.isEmpty()) {
    _clientId = _storage.get(keys::MQTT_ID);
    _secret = _storage.get(keys::MQTT_SECRET);
  }

  _channel.onCommand([this](IncomingCommand& in) { dispatch(in); });
  _connection.begin();
  _channel.begin(_clientId.c_str(), _secret.c_str());
  _begun = true;
  trackConnection();
  return !_clientId.isEmpty();
}

void Device::loop() {
  if (!_begun) return;

  _connection.loop();
  const bool networkUp = _connection.state() == NetState::Up;

  // O SNTP só pode subir com a pilha de rede pronta.
  if (networkUp && !_clockStarted) {
    _clock.begin();
    _clockStarted = true;
  }
  if (!_timeSynced && _clock.synced()) {
    _timeSynced = true;
    Log::info("Relógio sincronizado por NTP");
    emit(Event::TimeSynced);
  }

  _channel.loop(networkUp, _timeSynced);
  trackConnection();

  if (connected()) {
    // Estado pendente e anúncio da conexão saem num envio só: o pendente já
    // é o último estado declarado.
    if (_hasPendingState || _announcePending) {
      StateReport report = _lastState;
      _clock.isoNow(report.dtState, sizeof(report.dtState));
      if (_channel.sendStates(&report, 1, type())) {
        _hasPendingState = false;
        _announcePending = false;
      }
    }
    flushMeasurements();
  }
}

void Device::onCommand(const char* name, CommandHandler handler) {
  if (!name || !name[0]) return;
  for (size_t i = 0; i < _routeCount; i++) {
    if (_routes[i].name == name) {
      _routes[i].handler = handler;
      return;
    }
  }
  if (_routeCount == MAX_COMMANDS) {
    Log::error("Limite de %u comandos atingido; \"%s\" não foi registrado", (unsigned)MAX_COMMANDS, name);
    return;
  }
  _routes[_routeCount].name = name;
  _routes[_routeCount].handler = handler;
  _routeCount++;
}

void Device::dispatch(IncomingCommand& in) {
  // Reentrega do QoS 1: não executa de novo, só repete a resposta.
  if (const Ack* previous = _acks.find(in.msgId())) {
    Log::info("Comando %s (%s) repetido; reenviando o ACK", in.name(), in.msgId());
    _channel.sendAck(*previous);
    return;
  }

  if (strlen(in.msgId()) >= MSG_ID_LEN) {
    Log::error("msgId com %u caracteres não cabe no ACK (máximo %u): a plataforma não vai "
               "reconhecer a resposta. Atualize a biblioteca.",
               (unsigned)strlen(in.msgId()), (unsigned)(MSG_ID_LEN - 1));
  }

  Command cmd(*this, in);
  prepare(cmd);

  CommandHandler* handler = nullptr;
  for (size_t i = 0; i < _routeCount; i++) {
    if (_routes[i].name == in.name()) {
      handler = &_routes[i].handler;
      break;
    }
  }

  if (!handler || !*handler) {
    Log::warn("Comando \"%s\" sem handler; respondendo FAILED. Registre com onCommand(\"%s\", ...)",
              in.name(), in.name());
    cmd.fail("comando desconhecido", "UNKNOWN_COMMAND");
    return;
  }

  Log::info("Executando comando \"%s\"", in.name());
  (*handler)(cmd);
  if (!cmd.answered()) cmd.ok();
}

void Device::respond(const Ack& ack) {
  _acks.remember(ack);
  if (!_channel.sendAck(ack)) {
    Log::warn("ACK de %s não enviado (sem conexão); a plataforma marcará TIMEOUT", ack.msgId);
  }
}

bool Device::ack(const char* msgId, bool success, const char* message, const char* error,
                 const char* nodeId) {
  Ack a;
  copyText(a.msgId, sizeof(a.msgId), msgId);
  copyText(a.nodeId, sizeof(a.nodeId), nodeId);
  a.success = success;
  copyText(a.message, sizeof(a.message), message);
  copyText(a.error, sizeof(a.error), error);
  if (!a.msgId[0]) return false;
  _acks.remember(a);
  return _channel.sendAck(a);
}

bool Device::enqueue(Reading& reading) {
  _clock.isoNow(reading.dtMeasure, sizeof(reading.dtMeasure));
  bool kept;
  {
    std::lock_guard<std::mutex> guard(_batchLock);
    kept = _batch.push(reading);
  }
  if (!kept) {
    Log::warn("Lote cheio (%u leituras): a mais antiga foi descartada", (unsigned)SIMPIOT_BATCH_CAPACITY);
    emit(Event::MeasurementDropped);
    return false;
  }
  return true;
}

bool Device::publishState(StateReport& report) {
  _clock.isoNow(report.dtState, sizeof(report.dtState));
  _lastState = report;
  if (connected() && _channel.sendStates(&report, 1, type())) {
    _hasPendingState = false;
    return true;
  }
  // Sem conexão: guarda só o último estado e envia ao conectar.
  _hasPendingState = true;
  return false;
}

void Device::flushMeasurements() {
  const uint32_t now = millis();
  if (_everSent && now - _lastSentMs < _minIntervalMs) return;

  size_t consumed = 0;
  size_t waiting = 0;
  {
    // Segura o lote durante a montagem e o publish (alguns ms): uma task que
    // chame measure() nesse meio espera.
    std::lock_guard<std::mutex> guard(_batchLock);
    if (_batch.empty()) return;
    if (!_channel.sendMeasurements(_batch, type(), consumed)) return;
    _batch.dropFront(consumed);
    waiting = _batch.size();
  }

  _everSent = true;
  _lastSentMs = now;
  Log::debug("%u leitura(s) enviada(s); %u aguardando", (unsigned)consumed, (unsigned)waiting);
  emit(Event::MeasurementsSent);
}

bool Device::factoryReset() {
  bool ok = _storage.remove(keys::MQTT_ID);
  ok &= _storage.remove(keys::MQTT_SECRET);
  ok &= _storage.remove(keys::WIFI_SSID);
  ok &= _storage.remove(keys::WIFI_PASS);
  Log::info("Credenciais apagadas. Reinicie o dispositivo.");
  return ok;
}

void Device::trackConnection() {
  const NetState net = _connection.state();
  if (net != _lastNet) {
    switch (net) {
      case NetState::NoCredentials: emit(Event::NoWifiCredentials); break;
      case NetState::Connecting:    if (_lastNet != NetState::Down) emit(Event::WifiConnecting); break;
      case NetState::Up:            emit(Event::WifiUp); break;
      case NetState::Down:          if (_lastNet == NetState::Up) emit(Event::WifiDown); break;
    }
    _lastNet = net;
  }

  const ChannelState ch = _channel.state();
  if (ch != _lastChannel) {
    switch (ch) {
      case ChannelState::WaitingClock: emit(Event::WaitingClock); break;
      case ChannelState::Connecting:   emit(Event::MqttConnecting); break;
      case ChannelState::Connected:
        if (_announceOnConnect) _announcePending = true;
        emit(Event::Connected);
        break;
      case ChannelState::AuthRejected: emit(Event::AuthRejected); break;
      case ChannelState::Retrying:
      case ChannelState::WaitingNetwork:
        if (_lastChannel == ChannelState::Connected) emit(Event::Disconnected);
        break;
      case ChannelState::Idle: break;
    }
    _lastChannel = ch;
  }
}

void Device::emit(Event event) {
  Log::debug("Evento %s", eventName(event));
  if (_onStatus) _onStatus(event);
}

}  // namespace simpiot
