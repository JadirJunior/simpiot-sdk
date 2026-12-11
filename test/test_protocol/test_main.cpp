// Testes do protocolo, rodando no PC: pio test -e native
// Os casos seguem as regras do validador de payload da documentação
// (simpiot-lp/src/lib/payload-validator.ts) e do guia "Integração MQTT".

#include <unity.h>

#include <cmath>
#include <cstring>

#include "simpiot/protocol/protocol.h"

using namespace simpiot;

static char out[1024];

static Reading reading(const char* sensor, float value, int ch = 1, const char* nodeId = "",
                       const char* dt = "") {
  Reading r;
  copyText(r.sensor, sizeof(r.sensor), sensor);
  copyText(r.nodeId, sizeof(r.nodeId), nodeId);
  copyText(r.dtMeasure, sizeof(r.dtMeasure), dt);
  r.value = value;
  r.ch = ch;
  return r;
}

static JsonDocument parse(const char* json) {
  JsonDocument doc;
  TEST_ASSERT_EQUAL(DeserializationError::Ok, deserializeJson(doc, json).code());
  return doc;
}

void setUp() { out[0] = '\0'; }
void tearDown() {}

// ---------- medição ----------

void test_measure_self_formato_do_guia() {
  MeasureBatch batch;
  batch.push(reading("temperature", 23.5f, 1, "", "2026-05-13T09:49:00Z"));
  batch.push(reading("humidity", 68.0f, 2));

  size_t n = encodeMeasurements(batch, DeviceType::Self, out, sizeof(out));
  TEST_ASSERT_GREATER_THAN(0, n);

  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("self", doc["deviceType"]);
  TEST_ASSERT_FALSE(doc["msgId"].is<const char*>());  // a plataforma gera
  JsonArray list = doc["measurements"];
  TEST_ASSERT_EQUAL(2, list.size());

  TEST_ASSERT_EQUAL_STRING("temperature", list[0]["sensor"]);
  TEST_ASSERT_TRUE(list[0]["ch"].is<int>());          // número, nunca texto
  TEST_ASSERT_TRUE(list[0]["value"].is<float>());
  TEST_ASSERT_EQUAL_FLOAT(23.5f, list[0]["value"].as<float>());
  TEST_ASSERT_EQUAL_STRING("2026-05-13T09:49:00Z", list[0]["dtMeasure"]);
  TEST_ASSERT_FALSE(list[0]["nodeId"].is<const char*>());

  TEST_ASSERT_EQUAL(2, list[1]["ch"].as<int>());
  TEST_ASSERT_FALSE(list[1]["dtMeasure"].is<const char*>());  // omitido sem relógio
}

void test_measure_descarta_leituras_invalidas() {
  MeasureBatch batch;
  batch.push(reading("temperature", NAN));
  batch.push(reading("temperature", INFINITY));
  batch.push(reading("", 1.0f));
  batch.push(reading("ph", 6.5f, 0));
  batch.push(reading("ph", 6.5f, 1));

  encodeMeasurements(batch, DeviceType::Self, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL(1, doc["measurements"].size());
  TEST_ASSERT_EQUAL_STRING("ph", doc["measurements"][0]["sensor"]);
}

void test_measure_sem_leitura_valida_nao_gera_payload() {
  MeasureBatch batch;
  batch.push(reading("temperature", NAN));
  TEST_ASSERT_EQUAL(0, encodeMeasurements(batch, DeviceType::Self, out, sizeof(out)));
  TEST_ASSERT_EQUAL(0, encodeMeasurements(MeasureBatch(), DeviceType::Self, out, sizeof(out)));
}

void test_measure_gateway_exige_node_id() {
  MeasureBatch batch;
  batch.push(reading("temperature", 24.1f, 1, "node-sala"));
  batch.push(reading("temperature", 31.7f, 1, ""));

  encodeMeasurements(batch, DeviceType::Gateway, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("gateway", doc["deviceType"]);
  TEST_ASSERT_EQUAL(1, doc["measurements"].size());
  TEST_ASSERT_EQUAL_STRING("node-sala", doc["measurements"][0]["nodeId"]);
}

void test_measure_buffer_pequeno_retorna_zero() {
  MeasureBatch batch;
  batch.push(reading("temperature", 23.5f));
  char tiny[16];
  TEST_ASSERT_EQUAL(0, encodeMeasurements(batch, DeviceType::Self, tiny, sizeof(tiny)));
  TEST_ASSERT_EQUAL_STRING("", tiny);
}

void test_measure_parcial_envia_o_que_cabe() {
  MeasureBatch batch;
  batch.push(reading("temperature", NAN));  // inválida: consumida e descartada
  for (int i = 0; i < 10; i++) {
    batch.push(reading("temperature", 20.0f + i, 1, "", "2026-05-13T09:49:00Z"));
  }
  char small[300];
  size_t consumed = 0;
  size_t n = encodeMeasurements(batch, DeviceType::Self, small, sizeof(small), &consumed);
  TEST_ASSERT_GREATER_THAN(0, n);
  TEST_ASSERT_LESS_THAN(sizeof(small), n + 1);
  TEST_ASSERT_GREATER_THAN(1, consumed);
  TEST_ASSERT_LESS_THAN(batch.size(), consumed);

  JsonDocument doc = parse(small);
  TEST_ASSERT_EQUAL(consumed - 1, doc["measurements"].size());  // menos a NaN

  batch.dropFront(consumed);
  TEST_ASSERT_EQUAL_FLOAT(20.0f + (consumed - 1), batch.at(0).value);

  // Tudo cabendo: consome o lote inteiro.
  encodeMeasurements(batch, DeviceType::Self, out, sizeof(out), &consumed);
  TEST_ASSERT_EQUAL(batch.size(), consumed);
}

void test_lote_cheio_descarta_a_mais_antiga() {
  MeasureBatch batch;
  for (int i = 0; i < SIMPIOT_BATCH_CAPACITY; i++) {
    TEST_ASSERT_TRUE(batch.push(reading("s", (float)i)));
  }
  TEST_ASSERT_FALSE(batch.push(reading("s", 999.0f)));
  TEST_ASSERT_EQUAL(SIMPIOT_BATCH_CAPACITY, batch.size());
  TEST_ASSERT_EQUAL_FLOAT(1.0f, batch.at(0).value);
  TEST_ASSERT_EQUAL_FLOAT(999.0f, batch.at(SIMPIOT_BATCH_CAPACITY - 1).value);
}

// ---------- estado ----------

void test_state_self_com_extras() {
  StateReport report;
  report.state = DeviceState::Maintenance;
  report.battery = 88;
  report.signal = -62;
  copyText(report.dtState, sizeof(report.dtState), "2026-05-13T09:49:00Z");

  encodeStates(&report, 1, DeviceType::Self, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("self", doc["deviceType"]);
  TEST_ASSERT_TRUE(doc["data"].is<JsonObject>());
  TEST_ASSERT_EQUAL_STRING("MAINTENANCE", doc["data"]["state"]["status"]);
  TEST_ASSERT_EQUAL(88, doc["data"]["state"]["battery"].as<int>());
  TEST_ASSERT_EQUAL(-62, doc["data"]["state"]["signal"].as<int>());
  // dtState fica em data.dtState, não dentro de state
  TEST_ASSERT_EQUAL_STRING("2026-05-13T09:49:00Z", doc["data"]["dtState"]);
  TEST_ASSERT_FALSE(doc["data"]["state"]["dtState"].is<const char*>());
}

void test_state_self_sem_extras_omite_campos() {
  StateReport report;
  report.state = DeviceState::Error;
  encodeStates(&report, 1, DeviceType::Self, out, sizeof(out));
  JsonDocument doc = parse(out);
  JsonObject state = doc["data"]["state"];
  TEST_ASSERT_EQUAL(1, state.size());
  TEST_ASSERT_EQUAL_STRING("ERROR", state["status"]);
  TEST_ASSERT_FALSE(doc["data"]["dtState"].is<const char*>());
}

void test_state_gateway_em_lista() {
  StateReport reports[2];
  copyText(reports[0].nodeId, NODE_ID_LEN, "node-sala");
  reports[0].state = DeviceState::Measuring;
  copyText(reports[1].nodeId, NODE_ID_LEN, "node-externo");
  reports[1].state = DeviceState::Error;

  encodeStates(reports, 2, DeviceType::Gateway, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("gateway", doc["deviceType"]);
  TEST_ASSERT_TRUE(doc["data"].is<JsonArray>());
  TEST_ASSERT_EQUAL(2, doc["data"].size());
  TEST_ASSERT_EQUAL_STRING("node-externo", doc["data"][1]["nodeId"]);
  TEST_ASSERT_EQUAL_STRING("ERROR", doc["data"][1]["state"]["status"]);
}

// ---------- ACK ----------

void test_ack_completed_com_nulos() {
  Ack ack;
  copyText(ack.msgId, MSG_ID_LEN, "abc-123");
  copyText(ack.message, TEXT_LEN, "Relé acionado");

  encodeAck(ack, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("abc-123", doc["msgId"]);
  TEST_ASSERT_EQUAL_STRING("COMPLETED", doc["status"]);
  TEST_ASSERT_EQUAL_STRING("Relé acionado", doc["responseMessage"]);
  TEST_ASSERT_TRUE(doc["nodeId"].isNull());
  TEST_ASSERT_TRUE(doc["error"].isNull());
  TEST_ASSERT_NOT_NULL(strstr(out, "\"nodeId\":null"));
}

void test_ack_failed_com_node_e_erro() {
  Ack ack;
  copyText(ack.msgId, MSG_ID_LEN, "abc-123");
  copyText(ack.nodeId, NODE_ID_LEN, "node-sala");
  ack.success = false;
  copyText(ack.message, TEXT_LEN, "comando desconhecido");
  copyText(ack.error, TEXT_LEN, "UNKNOWN_COMMAND");

  encodeAck(ack, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING("FAILED", doc["status"]);
  TEST_ASSERT_EQUAL_STRING("node-sala", doc["nodeId"]);
  TEST_ASSERT_EQUAL_STRING("UNKNOWN_COMMAND", doc["error"]);
}

// msgId real da plataforma: dois UUIDs e a data (86 caracteres). Já foi
// cortado em 63 e o ACK não achava o comando.
void test_ack_msg_id_da_plataforma_inteiro() {
  const char* id =
      "cdb13319-369e-4fd6-b4ec-d1ad4340d87b-a0071e52-7de5-4ff7-aa9f-a8b1c2d3e4f5-202612110155";
  const char* json =
      "{\"header\":{\"msgId\":\"cdb13319-369e-4fd6-b4ec-d1ad4340d87b-a0071e52-7de5-4ff7-"
      "aa9f-a8b1c2d3e4f5-202612110155\",\"cmd\":\"start_measure\",\"route\":[]},\"command\":{}}";
  IncomingCommand cmd;
  TEST_ASSERT_TRUE(decodeCommand(json, strlen(json), cmd));
  TEST_ASSERT_EQUAL_STRING(id, cmd.msgId());

  Ack ack;
  copyText(ack.msgId, MSG_ID_LEN, cmd.msgId());
  encodeAck(ack, out, sizeof(out));
  JsonDocument doc = parse(out);
  TEST_ASSERT_EQUAL_STRING(id, doc["msgId"]);
}

void test_ack_sem_msg_id_nao_gera_payload() {
  Ack ack;
  TEST_ASSERT_EQUAL(0, encodeAck(ack, out, sizeof(out)));
}

// ---------- comando ----------

void test_command_do_guia() {
  const char* json =
      "{\"header\":{\"msgId\":\"id-1\",\"timestamp\":\"2026-10-07T14:30:00.000Z\","
      "\"cmd\":\"set_relay\",\"route\":[]},"
      "\"command\":{\"pin\":5,\"on\":true,\"durationSec\":10}}";
  IncomingCommand cmd;
  TEST_ASSERT_TRUE(decodeCommand(json, strlen(json), cmd));
  TEST_ASSERT_EQUAL_STRING("id-1", cmd.msgId());
  TEST_ASSERT_EQUAL_STRING("set_relay", cmd.name());
  TEST_ASSERT_EQUAL(0, cmd.routeSize());
  TEST_ASSERT_EQUAL(5, cmd.params()["pin"].as<int>());
  TEST_ASSERT_TRUE(cmd.params()["on"].as<bool>());
}

void test_command_com_rota() {
  const char* json =
      "{\"header\":{\"msgId\":\"id-2\",\"cmd\":\"ligar\",\"route\":[\"repetidor\",\"node-sala\"]},"
      "\"command\":{}}";
  IncomingCommand cmd;
  TEST_ASSERT_TRUE(decodeCommand(json, strlen(json), cmd));
  TEST_ASSERT_EQUAL(2, cmd.routeSize());
  TEST_ASSERT_EQUAL_STRING("repetidor", cmd.routeAt(0));
  TEST_ASSERT_EQUAL_STRING("node-sala", cmd.routeAt(1));
}

void test_command_sem_parametros() {
  const char* json = "{\"header\":{\"msgId\":\"id-3\",\"cmd\":\"stop_measure\"}}";
  IncomingCommand cmd;
  TEST_ASSERT_TRUE(decodeCommand(json, strlen(json), cmd));
  TEST_ASSERT_EQUAL(0, cmd.params()["interval"] | 0);
  TEST_ASSERT_EQUAL(0, cmd.routeSize());
}

void test_command_invalido() {
  IncomingCommand cmd;
  const char* broken = "{\"header\":";
  TEST_ASSERT_FALSE(decodeCommand(broken, strlen(broken), cmd));

  const char* noMsgId = "{\"header\":{\"cmd\":\"x\"}}";
  TEST_ASSERT_FALSE(decodeCommand(noMsgId, strlen(noMsgId), cmd));

  const char* noCmd = "{\"header\":{\"msgId\":\"a\"}}";
  TEST_ASSERT_FALSE(decodeCommand(noCmd, strlen(noCmd), cmd));

  TEST_ASSERT_FALSE(decodeCommand(nullptr, 0, cmd));
}

int main() {
  UNITY_BEGIN();
  RUN_TEST(test_measure_self_formato_do_guia);
  RUN_TEST(test_measure_descarta_leituras_invalidas);
  RUN_TEST(test_measure_sem_leitura_valida_nao_gera_payload);
  RUN_TEST(test_measure_gateway_exige_node_id);
  RUN_TEST(test_measure_buffer_pequeno_retorna_zero);
  RUN_TEST(test_measure_parcial_envia_o_que_cabe);
  RUN_TEST(test_lote_cheio_descarta_a_mais_antiga);
  RUN_TEST(test_state_self_com_extras);
  RUN_TEST(test_state_self_sem_extras_omite_campos);
  RUN_TEST(test_state_gateway_em_lista);
  RUN_TEST(test_ack_completed_com_nulos);
  RUN_TEST(test_ack_failed_com_node_e_erro);
  RUN_TEST(test_ack_msg_id_da_plataforma_inteiro);
  RUN_TEST(test_ack_sem_msg_id_nao_gera_payload);
  RUN_TEST(test_command_do_guia);
  RUN_TEST(test_command_com_rota);
  RUN_TEST(test_command_sem_parametros);
  RUN_TEST(test_command_invalido);
  return UNITY_END();
}
