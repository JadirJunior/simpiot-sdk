#pragma once

#include <functional>

#include "../protocol/protocol.h"

namespace simpiot {

enum class ChannelState : uint8_t {
  Idle,            // sem credenciais
  WaitingNetwork,
  WaitingClock,    // TLS verificado precisa do relógio certo
  Connecting,
  Connected,
  Retrying,        // falhou; nova tentativa agendada
  AuthRejected,    // credencial recusada: não tenta de novo
};

using CommandSink = std::function<void(IncomingCommand&)>;

// Caminho das mensagens entre o dispositivo e a plataforma. O perfil fala
// em "lote", "estado" e "ACK"; a implementação decide o formato e o meio
// (MQTT hoje; enlace de rádio para nós, depois).
class Channel {
 public:
  virtual ~Channel() = default;

  virtual void begin(const char* clientId, const char* secret) = 0;
  // Avança a conexão. `networkUp` e `clockSynced` vêm do Device.
  virtual void loop(bool networkUp, bool clockSynced) = 0;
  virtual ChannelState state() const = 0;

  // Envia o que couber do lote. true: as `consumed` primeiras leituras foram
  // tratadas (enviadas ou descartadas por inválidas) e saem do lote.
  // false: nada mudou; tente de novo depois.
  virtual bool sendMeasurements(const MeasureBatch& batch, DeviceType type, size_t& consumed) = 0;
  virtual bool sendStates(const StateReport* reports, size_t count, DeviceType type) = 0;
  virtual bool sendAck(const Ack& ack) = 0;
  virtual void onCommand(CommandSink sink) = 0;
};

}  // namespace simpiot
