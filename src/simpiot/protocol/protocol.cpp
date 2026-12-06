#include "protocol.h"

#include <cmath>

namespace simpiot {

const char* deviceTypeName(DeviceType type) {
  return type == DeviceType::Gateway ? "gateway" : "self";
}

const char* deviceStateName(DeviceState state) {
  switch (state) {
    case DeviceState::Online:      return "ONLINE";
    case DeviceState::Offline:     return "OFFLINE";
    case DeviceState::Measuring:   return "MEASURING";
    case DeviceState::Error:       return "ERROR";
    case DeviceState::Maintenance: return "MAINTENANCE";
  }
  return "ONLINE";
}

namespace {

// Serializa só se couber inteiro, com o terminador.
size_t writeIfFits(const JsonDocument& doc, char* out, size_t cap) {
  if (!out || cap == 0) return 0;
  size_t needed = measureJson(doc);
  if (needed + 1 > cap) {
    out[0] = '\0';
    return 0;
  }
  return serializeJson(doc, out, cap);
}

bool validReading(const Reading& r, DeviceType type) {
  if (!std::isfinite(r.value)) return false;
  if (r.sensor[0] == '\0') return false;
  if (r.ch < 1) return false;
  if (type == DeviceType::Gateway && r.nodeId[0] == '\0') return false;
  return true;
}

void fillState(JsonObject target, const StateReport& report) {
  JsonObject state = target["state"].to<JsonObject>();
  state["status"] = deviceStateName(report.state);
  if (report.battery >= 0) state["battery"] = report.battery;
  if (report.signal != 0) state["signal"] = report.signal;
  if (report.firmware[0]) state["firmware"] = report.firmware;
  if (report.dtState[0]) target["dtState"] = report.dtState;
}

}  // namespace

size_t encodeMeasurements(const MeasureBatch& batch, DeviceType type, char* out, size_t cap,
                          size_t* consumed) {
  JsonDocument doc;
  doc["deviceType"] = deviceTypeName(type);
  JsonArray list = doc["measurements"].to<JsonArray>();

  size_t i = 0;
  for (; i < batch.size(); i++) {
    const Reading& r = batch.at(i);
    if (!validReading(r, type)) continue;

    JsonObject item = list.add<JsonObject>();
    if (type == DeviceType::Gateway) item["nodeId"] = r.nodeId;
    item["sensor"] = r.sensor;
    item["ch"] = r.ch;
    item["value"] = r.value;
    if (r.dtMeasure[0]) item["dtMeasure"] = r.dtMeasure;

    // Modo parcial: para na primeira leitura que não cabe e a devolve ao lote.
    if (consumed && measureJson(doc) + 1 > cap) {
      list.remove(list.size() - 1);
      break;
    }
  }
  if (consumed) *consumed = i;

  if (list.size() == 0) {
    if (out && cap) out[0] = '\0';
    return 0;
  }
  return writeIfFits(doc, out, cap);
}

size_t encodeStates(const StateReport* reports, size_t count, DeviceType type, char* out, size_t cap) {
  if (!reports || count == 0) return 0;

  JsonDocument doc;
  doc["deviceType"] = deviceTypeName(type);

  if (type == DeviceType::Self) {
    fillState(doc["data"].to<JsonObject>(), reports[0]);
    return writeIfFits(doc, out, cap);
  }

  JsonArray list = doc["data"].to<JsonArray>();
  for (size_t i = 0; i < count; i++) {
    if (reports[i].nodeId[0] == '\0') continue;
    JsonObject item = list.add<JsonObject>();
    item["nodeId"] = reports[i].nodeId;
    fillState(item, reports[i]);
  }
  if (list.size() == 0) {
    if (out && cap) out[0] = '\0';
    return 0;
  }
  return writeIfFits(doc, out, cap);
}

size_t encodeAck(const Ack& ack, char* out, size_t cap) {
  if (ack.msgId[0] == '\0') return 0;

  JsonDocument doc;
  doc["msgId"] = ack.msgId;
  if (ack.nodeId[0]) doc["nodeId"] = ack.nodeId;
  else doc["nodeId"] = nullptr;
  doc["status"] = ack.success ? "COMPLETED" : "FAILED";
  doc["responseMessage"] = ack.message;
  if (ack.error[0]) doc["error"] = ack.error;
  else doc["error"] = nullptr;
  return writeIfFits(doc, out, cap);
}

bool decodeCommand(const char* json, size_t len, IncomingCommand& out) {
  out._doc.clear();
  if (!json || len == 0) return false;
  if (deserializeJson(out._doc, json, len) != DeserializationError::Ok) return false;
  if (!out._doc["header"]["msgId"].is<const char*>()) return false;
  if (!out._doc["header"]["cmd"].is<const char*>()) return false;
  return out.msgId()[0] != '\0' && out.name()[0] != '\0';
}

}  // namespace simpiot
