#pragma once

#include "device.h"

namespace simpiot {

// Perfil self: o dispositivo conectado ao broker é o próprio coletor.
class SelfDevice : public Device {
 public:
  using Device::Device;

  // `sensor` é a key da categoria no modelo de dispositivo; `ch` começa em 1.
  // A leitura entra no lote e sai no próximo envio permitido pelo plano.
  bool measure(const char* sensor, float value, int ch = 1) {
    Reading r;
    copyText(r.sensor, sizeof(r.sensor), sensor);
    r.value = value;
    r.ch = ch;
    return enqueue(r);
  }

  // ONLINE e OFFLINE são automáticos; use para MEASURING, ERROR e MAINTENANCE.
  bool setState(DeviceState state, const StateExtras& extras = StateExtras()) {
    StateReport report;
    report.state = state;
    report.battery = extras.battery;
    report.signal = extras.signal;
    copyText(report.firmware, sizeof(report.firmware), extras.firmware);
    return publishState(report);
  }

 protected:
  DeviceType type() const override { return DeviceType::Self; }
};

}  // namespace simpiot
