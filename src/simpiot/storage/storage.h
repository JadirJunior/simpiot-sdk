#pragma once

#include <Arduino.h>

namespace simpiot {

// Memória persistente de chave e valor. A biblioteca guarda aqui Wi-Fi e
// credenciais (ver keys.h); a aplicação pode guardar os próprios dados.
//
// Chaves: de 1 a 15 caracteres, sem '/'. É o limite da NVS do ESP32, e as
// outras implementações seguem a mesma regra para serem trocáveis.
class Storage {
 public:
  virtual ~Storage() = default;

  virtual bool begin() = 0;
  virtual bool put(const char* key, const String& value) = 0;
  virtual String get(const char* key, const String& fallback = String()) = 0;
  virtual bool has(const char* key) = 0;
  virtual bool remove(const char* key) = 0;
  // Apaga só o que pertence à biblioteca (namespace ou pasta "simpiot").
  virtual bool clear() = 0;

  static constexpr size_t MAX_KEY_LEN = 15;

  static bool validKey(const char* key) {
    if (!key) return false;
    size_t len = strlen(key);
    return len > 0 && len <= MAX_KEY_LEN && strchr(key, '/') == nullptr;
  }
};

}  // namespace simpiot
