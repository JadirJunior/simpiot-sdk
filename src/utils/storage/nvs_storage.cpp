#include "nvs_storage.h"

NVSStorage::NVSStorage(const char* namespaceName)
    : ns(namespaceName), handle(0), initialized(false) {}

NVSStorage::~NVSStorage() {
  if (initialized) {
    nvs_close(handle);
  }
}

bool NVSStorage::begin() {
  esp_err_t err = nvs_flash_init();
  if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
    nvs_flash_erase();
    err = nvs_flash_init();
  }
  if (err != ESP_OK) return false;

  err = nvs_open(ns, NVS_READWRITE, &handle);
  if (err != ESP_OK) return false;

  initialized = true;
  return true;
}

bool NVSStorage::save(const String& key, const String& value) {
  if (!initialized) return false;

  esp_err_t err = nvs_set_str(handle, key.c_str(), value.c_str());
  if (err != ESP_OK) return false;

  return nvs_commit(handle) == ESP_OK;
}

String NVSStorage::get(const String& key) const {
  if (!initialized) return String("");

  size_t len = 0;
  esp_err_t err = nvs_get_str(handle, key.c_str(), nullptr, &len);
  if (err != ESP_OK || len == 0) return String("");

  char* buf = new char[len];
  err = nvs_get_str(handle, key.c_str(), buf, &len);
  String result = (err == ESP_OK) ? String(buf) : String("");
  delete[] buf;
  return result;
}

bool NVSStorage::remove(const String& key) {
  if (!initialized) return false;

  esp_err_t err = nvs_erase_key(handle, key.c_str());
  if (err != ESP_OK) return false;

  return nvs_commit(handle) == ESP_OK;
}

void NVSStorage::clear() {
  if (!initialized) return;

  nvs_erase_all(handle);
  nvs_commit(handle);
}
