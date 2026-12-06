#pragma once

// Chaves que a biblioteca grava no storage. A NVS do ESP32 aceita no máximo
// 15 caracteres por chave: não aumente esses nomes.
namespace simpiot {
namespace keys {
constexpr const char* WIFI_SSID   = "wifi_ssid";
constexpr const char* WIFI_PASS   = "wifi_pass";
constexpr const char* MQTT_ID     = "mqtt_id";
constexpr const char* MQTT_SECRET = "mqtt_secret";
}  // namespace keys
}  // namespace simpiot
