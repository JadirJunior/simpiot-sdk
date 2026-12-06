#pragma once

#include <stddef.h>

namespace simpiot {

// Relógio em UTC sincronizado por NTP. Enquanto não sincroniza, as medições
// saem sem dtMeasure e a plataforma usa a hora de chegada.
class Clock {
 public:
  explicit Clock(const char* server = nullptr) : _server(server) {}

  void begin();                                  // inicia o SNTP (não bloqueia)
  bool synced() const;
  bool isoNow(char* out, size_t cap) const;      // "2026-05-13T09:49:00Z"

 private:
  const char* _server;
  bool _started = false;
};

}  // namespace simpiot
