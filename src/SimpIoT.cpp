#include <SimpIoT.h>
#include "network/wifi_manager.h"
#include "network/mqtt_manager.h"
#include "utils/nvs_storage.h"
#include "utils/littlefs_storage.h"
#include "utils/spiffs_storage.h"

struct SimpIoTSDK::Impl {
  IStorage* storage;
  WiFiManager* wifi;
  MqttManager* mqtt;
};

static SimpIoTSDK::Impl* _impl = nullptr;

SimpIoTSDK::SimpIoTSDK(const SimpIoTOptions& options) {
  _impl = new Impl();

  switch (options.storage) {
    case StorageType::LITTLEFS: _impl->storage = new LittleFSStorage(); break;
    case StorageType::SPIFFS:   _impl->storage = new SPIFFSStorage();   break;
    default:                    _impl->storage = new NVSStorage("app"); break;
  }

  _impl->wifi = new WiFiManager(options.wifi, _impl->storage);
  _impl->mqtt = new MqttManager(_impl->storage);
}

void SimpIoTSDK::begin() {
  _impl->storage->begin();
  _impl->wifi->connect();
  _impl->mqtt->begin();
}

MqttHandler& SimpIoTSDK::mqtt() {
  return *_impl->mqtt;
}
