#ifndef LITTLEFS_STORAGE_H
#define LITTLEFS_STORAGE_H

#include "storage.h"
#include <LittleFS.h>

class LittleFSStorage : public IStorage {
  public:
    bool begin() override;
    bool save(const String& key, const String& value) override;
    String get(const String& key) const override;
    bool remove(const String& key) override;
    void clear() override;

  private:
    bool initialized = false;

    String keyToPath(const String& key) const;
};

#endif // LITTLEFS_STORAGE_H
