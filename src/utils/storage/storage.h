#ifndef STORAGE_H
#define STORAGE_H

#include <Arduino.h>

class IStorage {
  public:
    virtual bool begin() = 0;
    virtual bool save(const String& key, const String& value) = 0;
    virtual String get(const String& key) const = 0;
    virtual bool remove(const String& key) = 0;
    virtual void clear() = 0;
    virtual ~IStorage() = default;
};

#endif // STORAGE_H
