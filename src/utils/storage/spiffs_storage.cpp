#include "spiffs_storage.h"

bool SPIFFSStorage::begin() {
  if (!SPIFFS.begin(true)) return false;
  initialized = true;
  return true;
}

String SPIFFSStorage::keyToPath(const String& key) const {
  return String("/") + key + ".txt";
}

bool SPIFFSStorage::save(const String& key, const String& value) {
  if (!initialized) return false;

  File f = SPIFFS.open(keyToPath(key), "w");
  if (!f) return false;

  bool ok = f.print(value) > 0;
  f.close();
  return ok;
}

String SPIFFSStorage::get(const String& key) const {
  if (!initialized) return String("");

  File f = SPIFFS.open(keyToPath(key), "r");
  if (!f) return String("");

  String value = f.readString();
  f.close();
  return value;
}

bool SPIFFSStorage::remove(const String& key) {
  if (!initialized) return false;
  return SPIFFS.remove(keyToPath(key));
}

void SPIFFSStorage::clear() {
  if (!initialized) return;

  SPIFFS.format();
}
