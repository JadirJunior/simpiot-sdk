#pragma once

#include "storage.h"

namespace simpiot {

// Guarda em RAM: some ao reiniciar. Para testes e para quem passa tudo no
// código e não quer gravar nada na flash.
class MemoryStorage : public Storage {
 public:
  static constexpr size_t CAPACITY = 16;

  bool begin() override { return true; }

  bool put(const char* key, const String& value) override {
    if (!validKey(key)) return false;
    int i = find(key);
    if (i < 0) {
      if (_count == CAPACITY) return false;
      i = _count++;
      _keys[i] = key;
    }
    _values[i] = value;
    return true;
  }

  String get(const char* key, const String& fallback = String()) override {
    int i = find(key);
    return i < 0 ? fallback : _values[i];
  }

  bool has(const char* key) override { return find(key) >= 0; }

  bool remove(const char* key) override {
    int i = find(key);
    if (i < 0) return true;
    _count--;
    _keys[i] = _keys[_count];
    _values[i] = _values[_count];
    return true;
  }

  bool clear() override {
    _count = 0;
    return true;
  }

 private:
  int find(const char* key) const {
    if (!validKey(key)) return -1;
    for (size_t i = 0; i < _count; i++) {
      if (_keys[i] == key) return (int)i;
    }
    return -1;
  }

  String _keys[CAPACITY];
  String _values[CAPACITY];
  size_t _count = 0;
};

}  // namespace simpiot
