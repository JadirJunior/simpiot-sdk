#include "littlefs_storage.h"

bool LittleFSStorage::begin() {
  if (!LittleFS.begin(true)) return false;
  initialized = true;
  return true;
}

String LittleFSStorage::keyToPath(const String& key) const {
  return String("/") + key + ".txt";
}

bool LittleFSStorage::save(const String& key, const String& value) {
  if (!initialized) return false;

  File f = LittleFS.open(keyToPath(key), "w");
  if (!f) return false;

  bool ok = f.print(value) > 0;
  f.close();
  return ok;
}

String LittleFSStorage::get(const String& key) const {
  if (!initialized) return String("");

  File f = LittleFS.open(keyToPath(key), "r");
  if (!f) return String("");

  String value = f.readString();
  f.close();
  return value;
}

bool LittleFSStorage::remove(const String& key) {
  if (!initialized) return false;
  return LittleFS.remove(keyToPath(key));
}

void LittleFSStorage::clear() {
  if (!initialized) return;

  File root = LittleFS.open("/");
  File f = root.openNextFile();
  while (f) {
    LittleFS.remove(f.path());
    f = root.openNextFile();
  }
}
