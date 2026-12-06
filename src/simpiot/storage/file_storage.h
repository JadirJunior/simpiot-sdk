#pragma once

#include <FS.h>

#include "storage.h"

namespace simpiot {

// Base para storages em sistema de arquivos: um arquivo por chave dentro de
// /simpiot. clear() apaga só essa pasta, nunca o resto da partição.
class FileStorage : public Storage {
 public:
  bool begin() override;
  bool put(const char* key, const String& value) override;
  String get(const char* key, const String& fallback = String()) override;
  bool has(const char* key) override;
  bool remove(const char* key) override;
  bool clear() override;

 protected:
  explicit FileStorage(fs::FS& fs) : _fs(fs) {}
  virtual bool mount() = 0;

 private:
  String pathOf(const char* key) const;

  fs::FS& _fs;
  bool _mounted = false;
};

class LittleFsStorage : public FileStorage {
 public:
  LittleFsStorage();
 protected:
  bool mount() override;
};

// Para projetos que já usam SPIFFS. Em projetos novos, prefira LittleFS.
class SpiffsStorage : public FileStorage {
 public:
  SpiffsStorage();
 protected:
  bool mount() override;
};

}  // namespace simpiot
