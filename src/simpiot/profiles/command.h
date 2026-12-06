#pragma once

#include <functional>

#include "../protocol/types.h"

namespace simpiot {

class Device;

// Comando entregue ao handler de onCommand(). Os parâmetros vêm do objeto
// "command" do payload, com o valor padrão quando faltam ou têm outro tipo.
// Os textos devolvidos valem só durante o handler.
class Command {
 public:
  const char* name() const { return _in.name(); }
  const char* msgId() const { return _in.msgId(); }

  // Gateway: nó de destino e rota até ele. Vazios no perfil self.
  const char* nodeId() const { return _nodeId; }
  size_t routeSize() const { return _in.routeSize(); }
  const char* routeAt(size_t i) const { return _in.routeAt(i); }

  bool has(const char* key) const { return !_in.params()[key].isNull(); }
  int getInt(const char* key, int fallback = 0) const { return _in.params()[key] | fallback; }
  float getFloat(const char* key, float fallback = 0) const { return _in.params()[key] | fallback; }
  bool getBool(const char* key, bool fallback = false) const { return _in.params()[key] | fallback; }
  const char* getString(const char* key, const char* fallback = "") const {
    return _in.params()[key] | fallback;
  }
  // Acesso direto ao JSON, para parâmetros aninhados.
  JsonObjectConst params() const { return _in.params(); }

  // Respondem o comando (ACK). Sem nenhuma das duas, o ACK é COMPLETED ao
  // fim do handler.
  void ok(const char* message = "");
  void fail(const char* message, const char* error = nullptr);
  // Responde depois, com device.ack(msgId, ...), para ações demoradas.
  void defer() { _deferred = true; }

  bool answered() const { return _answered || _deferred; }

 private:
  friend class Device;
  Command(Device& device, IncomingCommand& in) : _device(device), _in(in) {}
  void setNodeId(const char* nodeId) { copyText(_nodeId, sizeof(_nodeId), nodeId); }

  Device& _device;
  IncomingCommand& _in;
  char _nodeId[NODE_ID_LEN] = "";
  bool _answered = false;
  bool _deferred = false;
};

using CommandHandler = std::function<void(Command&)>;

}  // namespace simpiot
