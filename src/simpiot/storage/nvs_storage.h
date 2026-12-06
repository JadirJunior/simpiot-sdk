#pragma once

#include <Preferences.h>

#include "storage.h"

namespace simpiot {

// NVS do ESP32, pela Preferences. É o padrão: resiste a queda de energia e
// não precisa de partição de arquivos.
class NvsStorage : public Storage {
 public:
  explicit NvsStorage(const char* ns = "simpiot") : _ns(ns) {}
  ~NvsStorage() override { if (_open) _prefs.end(); }

  bool begin() override;
  bool put(const char* key, const String& value) override;
  String get(const char* key, const String& fallback = String()) override;
  bool has(const char* key) override;
  bool remove(const char* key) override;
  bool clear() override;

 private:
  const char* _ns;
  Preferences _prefs;
  bool _open = false;
};

}  // namespace simpiot
