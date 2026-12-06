#include "nvs_storage.h"

namespace simpiot {

bool NvsStorage::begin() {
  if (_open) return true;
  _open = _prefs.begin(_ns, false);
  return _open;
}

bool NvsStorage::put(const char* key, const String& value) {
  if (!_open || !validKey(key)) return false;
  // putString devolve 0 tanto na falha quanto num valor vazio.
  return _prefs.putString(key, value) == value.length() &&
         (value.length() > 0 || _prefs.isKey(key));
}

String NvsStorage::get(const char* key, const String& fallback) {
  if (!_open || !validKey(key) || !_prefs.isKey(key)) return fallback;
  return _prefs.getString(key, fallback);
}

bool NvsStorage::has(const char* key) {
  return _open && validKey(key) && _prefs.isKey(key);
}

bool NvsStorage::remove(const char* key) {
  if (!_open || !validKey(key)) return false;
  if (!_prefs.isKey(key)) return true;
  return _prefs.remove(key);
}

bool NvsStorage::clear() {
  return _open && _prefs.clear();
}

}  // namespace simpiot
