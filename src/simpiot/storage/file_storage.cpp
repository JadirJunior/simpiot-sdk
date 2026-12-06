#include "file_storage.h"

#include <LittleFS.h>
#include <SPIFFS.h>

#include <vector>

namespace simpiot {

namespace {
constexpr const char* DIR = "/simpiot";
}

String FileStorage::pathOf(const char* key) const {
  return String(DIR) + "/" + key;
}

bool FileStorage::begin() {
  if (_mounted) return true;
  _mounted = mount();
  if (_mounted && !_fs.exists(DIR)) _fs.mkdir(DIR);  // SPIFFS ignora pastas
  return _mounted;
}

bool FileStorage::put(const char* key, const String& value) {
  if (!_mounted || !validKey(key)) return false;
  File f = _fs.open(pathOf(key), FILE_WRITE);
  if (!f) return false;
  size_t written = f.print(value);
  f.close();
  return written == value.length();
}

String FileStorage::get(const char* key, const String& fallback) {
  if (!_mounted || !validKey(key)) return fallback;
  String path = pathOf(key);
  if (!_fs.exists(path)) return fallback;
  File f = _fs.open(path, FILE_READ);
  if (!f) return fallback;
  String value = f.readString();
  f.close();
  return value;
}

bool FileStorage::has(const char* key) {
  return _mounted && validKey(key) && _fs.exists(pathOf(key));
}

bool FileStorage::remove(const char* key) {
  if (!_mounted || !validKey(key)) return false;
  String path = pathOf(key);
  return !_fs.exists(path) || _fs.remove(path);
}

bool FileStorage::clear() {
  if (!_mounted) return false;

  // Junta os caminhos antes de apagar: remover durante a listagem pula itens.
  // No LittleFS a pasta existe e é listada direto; no SPIFFS não há pastas,
  // então a raiz é listada e filtrada pelo prefixo.
  std::vector<String> paths;
  const String prefix = String(DIR) + "/";

  File dir = _fs.open(DIR);
  bool realDir = dir && dir.isDirectory();
  if (!realDir) {
    if (dir) dir.close();
    dir = _fs.open("/");
  }
  if (!dir) return false;

  for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
    String path = f.path();
    f.close();
    if (realDir || path.startsWith(prefix)) paths.push_back(path);
  }
  dir.close();

  bool ok = true;
  for (const String& path : paths) ok &= _fs.remove(path);
  return ok;
}

LittleFsStorage::LittleFsStorage() : FileStorage(LittleFS) {}
bool LittleFsStorage::mount() { return LittleFS.begin(true); }

SpiffsStorage::SpiffsStorage() : FileStorage(SPIFFS) {}
bool SpiffsStorage::mount() { return SPIFFS.begin(true); }

}  // namespace simpiot
