#ifndef NVS_STORAGE_H
#define NVS_STORAGE_H

#include "storage.h"
#include <nvs_flash.h>
#include <nvs.h>

class NVSStorage : public IStorage {
  public:
    explicit NVSStorage(const char* namespaceName = "app");
    ~NVSStorage() override;

    bool begin() override;
    bool save(const String& key, const String& value) override;
    String get(const String& key) const override;
    bool remove(const String& key) override;
    void clear() override;

  private:
    const char* ns;
    nvs_handle_t handle;
    bool initialized;
};

#endif // NVS_STORAGE_H
