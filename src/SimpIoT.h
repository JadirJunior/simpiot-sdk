#pragma once

// SimpIoT SDK — conecta dispositivos ESP32 à plataforma SimpIoT.
// https://simpiot.com.br/docs
//
// Uso mínimo:
//
//   #include <SimpIoT.h>
//
//   SimpIoT iot("MQTT_CLIENT_ID", "MQTT_SECRET");
//
//   void setup() {
//     iot.onCommand("ligar_rele", [](SimpIoTCommand& cmd) {
//       digitalWrite(5, cmd.getBool("on", true));
//       cmd.ok("Relé acionado");
//     });
//     iot.begin("MinhaRede", "senhaWifi");
//   }
//
//   void loop() {
//     iot.loop();
//     iot.every(10000, [] { iot.measure("temperature", lerTemperatura()); });
//   }

#include "simpiot/config.h"
#include "simpiot/keys.h"
#include "simpiot/protocol/protocol.h"
#include "simpiot/storage/storage.h"
#include "simpiot/storage/nvs_storage.h"
#include "simpiot/storage/file_storage.h"
#include "simpiot/storage/memory_storage.h"
#include "simpiot/connection/connection.h"
#include "simpiot/connection/wifi_connection.h"
#include "simpiot/channel/channel.h"
#include "simpiot/channel/mqtt_channel.h"
#include "simpiot/util/clock.h"
#include "simpiot/util/log.h"
#include "simpiot/profiles/events.h"
#include "simpiot/profiles/command.h"
#include "simpiot/profiles/device.h"
#include "simpiot/profiles/self_device.h"
#include "simpiot/facade/simpiot.h"

// Nomes curtos para o uso comum, sem precisar do namespace.
using SimpIoTCommand = simpiot::Command;
using SimpIoTEvent = simpiot::Event;
using SimpIoTState = simpiot::DeviceState;
using SimpIoTStateExtras = simpiot::StateExtras;
using SimpIoTTls = simpiot::TlsMode;
using SimpIoTLogLevel = simpiot::LogLevel;
