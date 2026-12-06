#include "mqtt_channel.h"

#include "../util/log.h"
#include "root_ca.h"

namespace simpiot {

namespace {
// Insistir em intervalos curtos faz o broker banir o dispositivo.
constexpr uint32_t RETRY_MIN_MS = 5000;
constexpr uint32_t RETRY_MAX_MS = 5UL * 60UL * 1000UL;
constexpr uint32_t CLOCK_WARN_MS = 30000;
constexpr uint16_t KEEPALIVE_S = 60;
constexpr uint16_t SOCKET_TIMEOUT_S = 10;
}  // namespace

MqttChannel::MqttChannel() : _mqtt(_net) {}

void MqttChannel::setHost(const char* host, uint16_t port) {
  _host = host ? host : SIMPIOT_DEFAULT_HOST;
  _port = port;
}

void MqttChannel::begin(const char* clientId, const char* secret) {
  _clientId = clientId ? clientId : "";
  _secret = secret ? secret : "";
  if (_mqtt.connected()) _mqtt.disconnect();

  if (_clientId.isEmpty() || _secret.isEmpty()) {
    _state = ChannelState::Idle;
    Log::warn("Sem credenciais MQTT: informe o mqttClientId e o secret do painel");
    return;
  }

  _topicMeasure = _clientId + "/telemetry/measure";
  _topicState = _clientId + "/telemetry/state";
  _topicCmd = _clientId + "/cmd";
  _topicAck = _clientId + "/cmd/ack";

  if (_tls == TlsMode::Verified) {
    _net.setCACert(ROOT_CA_ISRG_X1);
  } else {
    _net.setInsecure();
    Log::warn("TLS sem verificação de certificado (TlsMode::Insecure): use só em desenvolvimento");
  }
  _net.setHandshakeTimeout(SOCKET_TIMEOUT_S);

  _mqtt.setServer(_host.c_str(), _port);
  _mqtt.setBufferSize(SIMPIOT_MQTT_BUFFER);
  _mqtt.setKeepAlive(KEEPALIVE_S);
  _mqtt.setSocketTimeout(SOCKET_TIMEOUT_S);
  _mqtt.setCallback([this](char* topic, uint8_t* payload, unsigned int length) {
    handleMessage(topic, payload, length);
  });

  _retryDelayMs = RETRY_MIN_MS;
  _clockWarned = false;
  _state = ChannelState::WaitingNetwork;
  _stamp = millis();
}

void MqttChannel::loop(bool networkUp, bool clockSynced) {
  const uint32_t now = millis();

  switch (_state) {
    case ChannelState::Idle:
    case ChannelState::AuthRejected:
      return;

    case ChannelState::Connected:
      if (_mqtt.loop()) return;
      Log::warn("Conexão MQTT perdida (estado %d)", _mqtt.state());
      _retryDelayMs = RETRY_MIN_MS;
      _state = networkUp ? ChannelState::Retrying : ChannelState::WaitingNetwork;
      _stamp = now;
      return;

    case ChannelState::Retrying:
      if (!networkUp) { _state = ChannelState::WaitingNetwork; return; }
      if (now - _stamp < _retryDelayMs) return;
      _retryDelayMs = min(_retryDelayMs * 2, RETRY_MAX_MS);
      break;  // tenta abaixo

    case ChannelState::WaitingNetwork:
    case ChannelState::WaitingClock:
    case ChannelState::Connecting:
      if (!networkUp) { _state = ChannelState::WaitingNetwork; return; }
      break;
  }

  // Rede de pé. TLS verificado confere a validade do certificado, então
  // precisa do relógio certo antes do handshake.
  if (_tls == TlsMode::Verified && !clockSynced) {
    if (_state != ChannelState::WaitingClock) {
      _state = ChannelState::WaitingClock;
      _stamp = now;
    } else if (!_clockWarned && now - _stamp > CLOCK_WARN_MS) {
      _clockWarned = true;
      Log::warn("Relógio ainda sem NTP; o TLS verificado espera por ele. "
                "Confira se a rede libera NTP (porta 123) ou use TlsMode::Insecure");
    }
    return;
  }

  tryConnect();
}

void MqttChannel::tryConnect() {
  _state = ChannelState::Connecting;
  Log::info("Conectando ao broker %s:%u...", _host.c_str(), _port);

  // Bloqueia durante o handshake TLS (alguns segundos): limite do PubSubClient.
  if (_mqtt.connect(_clientId.c_str(), _clientId.c_str(), _secret.c_str())) {
    _state = ChannelState::Connected;
    _retryDelayMs = RETRY_MIN_MS;
    _mqtt.subscribe(_topicCmd.c_str(), 1);
    Log::info("Conectado ao SimpIoT como %s", _clientId.c_str());
    return;
  }

  const int rc = _mqtt.state();
  if (rc == MQTT_CONNECT_BAD_CLIENT_ID || rc == MQTT_CONNECT_BAD_CREDENTIALS ||
      rc == MQTT_CONNECT_UNAUTHORIZED) {
    _state = ChannelState::AuthRejected;
    Log::error("Credencial recusada pelo broker (código %d). Confira o mqttClientId e o secret; "
               "se o secret se perdeu, gere outro no painel. Sem novas tentativas até reiniciar.",
               rc);
    return;
  }

  _state = ChannelState::Retrying;
  _stamp = millis();
  if (rc == MQTT_CONNECT_FAILED && _tls == TlsMode::Verified) {
    Log::warn("Falha ao conectar (TLS ou rede). Nova tentativa em %lu s",
              (unsigned long)(_retryDelayMs / 1000));
  } else {
    Log::warn("Falha ao conectar (código %d). Nova tentativa em %lu s", rc,
              (unsigned long)(_retryDelayMs / 1000));
  }
}

void MqttChannel::handleMessage(char* topic, uint8_t* payload, unsigned int length) {
  if (_topicCmd != topic) return;

  // Os textos são copiados para o documento do comando: o buffer do
  // PubSubClient pode ser reusado pelo ACK publicado dentro do handler.
  IncomingCommand cmd;
  if (!decodeCommand(reinterpret_cast<const char*>(payload), length, cmd)) {
    Log::warn("Comando ignorado: JSON inválido ou sem header.msgId/header.cmd");
    return;
  }
  Log::debug("Comando recebido: %s (%s)", cmd.name(), cmd.msgId());
  if (_sink) _sink(cmd);
}

bool MqttChannel::publish(const String& topic, size_t length) {
  if (_state != ChannelState::Connected || length == 0) return false;
  if (!_mqtt.publish(topic.c_str(), reinterpret_cast<const uint8_t*>(_out), length, false)) {
    Log::warn("Falha ao publicar em %s", topic.c_str());
    return false;
  }
  return true;
}

bool MqttChannel::sendMeasurements(const MeasureBatch& batch, DeviceType type, size_t& consumed) {
  consumed = 0;
  if (_state != ChannelState::Connected) return false;
  size_t length = encodeMeasurements(batch, type, _out, sizeof(_out), &consumed);
  if (length == 0) {
    if (batch.empty()) return false;
    if (consumed == 0) {
      // A primeira leitura sozinha não cabe no buffer: sem descartá-la, o
      // lote nunca andaria.
      consumed = 1;
      Log::warn("Leitura \"%s\" descartada: não cabe no buffer MQTT (SIMPIOT_MQTT_BUFFER)",
                batch.at(0).sensor);
    } else {
      Log::warn("%u leitura(s) inválida(s) descartada(s) (valor NaN, sensor vazio ou ch < 1)",
                (unsigned)consumed);
    }
    return true;
  }
  if (!publish(_topicMeasure, length)) {
    consumed = 0;
    return false;
  }
  return true;
}

bool MqttChannel::sendStates(const StateReport* reports, size_t count, DeviceType type) {
  if (_state != ChannelState::Connected) return false;
  return publish(_topicState, encodeStates(reports, count, type, _out, sizeof(_out)));
}

bool MqttChannel::sendAck(const Ack& ack) {
  if (_state != ChannelState::Connected) return false;
  return publish(_topicAck, encodeAck(ack, _out, sizeof(_out)));
}

}  // namespace simpiot
