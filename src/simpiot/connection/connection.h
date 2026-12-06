#pragma once

#include <stdint.h>

namespace simpiot {

enum class NetState : uint8_t {
  NoCredentials,  // não há rede configurada
  Connecting,
  Up,
  Down,           // caiu ou falhou; nova tentativa agendada
};

// Rede por baixo do MQTT (Wi-Fi hoje; Ethernet ou celular depois).
// loop() só avança a máquina de estados: nunca espera a rede.
class Connection {
 public:
  virtual ~Connection() = default;
  virtual void begin() = 0;
  virtual void loop() = 0;
  virtual NetState state() const = 0;
};

}  // namespace simpiot
