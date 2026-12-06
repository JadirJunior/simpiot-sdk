#ifndef SPIFFS_STORAGE_H
#define SPIFFS_STORAGE_H

#include "storage.h"
#include <SPIFFS.h>

class SPIFFSStorage : public IStorage {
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

#endif // SPIFFS_STORAGE_H
