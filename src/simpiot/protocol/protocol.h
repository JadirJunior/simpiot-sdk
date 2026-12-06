#pragma once

// Monta e lê os payloads do SimpIoT, sem rede. O formato segue o guia
// "Integração MQTT" da documentação. Todas as funções de encode escrevem um
// texto terminado em '\0' e devolvem o tamanho, ou 0 quando não há nada a
// enviar ou o buffer não comporta.

#include "types.h"

namespace simpiot {

// {mqttClientId}/telemetry/measure. Leituras inválidas ficam de fora: valor
// NaN/infinito, sensor vazio, ch < 1 e, no gateway, leitura sem nodeId.
//
// Sem `consumed`, é tudo ou nada: se o lote não couber, retorna 0. Com
// `consumed`, monta o que couber a partir do início e informa quantas
// leituras do lote foram usadas (válidas ou descartadas); o resto fica para
// o próximo envio.
size_t encodeMeasurements(const MeasureBatch& batch, DeviceType type, char* out, size_t cap,
                          size_t* consumed = nullptr);

// {mqttClientId}/telemetry/state. No self, usa só reports[0] e manda "data"
// como objeto; no gateway, "data" é uma lista e cada item precisa de nodeId.
size_t encodeStates(const StateReport* reports, size_t count, DeviceType type, char* out, size_t cap);

// {mqttClientId}/cmd/ack.
size_t encodeAck(const Ack& ack, char* out, size_t cap);

// Lê o comando. Falha com JSON inválido ou sem header.msgId/header.cmd.
bool decodeCommand(const char* json, size_t len, IncomingCommand& out);

}  // namespace simpiot
