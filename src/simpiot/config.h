#pragma once

// Endereço do broker do SimpIoT. É o único lugar da biblioteca com o domínio.
// Para outro ambiente, defina antes de incluir <SimpIoT.h> ou use
// MqttChannel::setHost() em tempo de execução.
#ifndef SIMPIOT_DEFAULT_HOST
#define SIMPIOT_DEFAULT_HOST "mqtt.simpiot.com.br"
#endif

#ifndef SIMPIOT_DEFAULT_PORT
#define SIMPIOT_DEFAULT_PORT 8883
#endif

#ifndef SIMPIOT_NTP_SERVER
#define SIMPIOT_NTP_SERVER "pool.ntp.org"
#endif

// Tamanho do buffer MQTT (bytes). Precisa caber o maior comando e um lote de
// medições; o que não couber num envio segue no próximo.
#ifndef SIMPIOT_MQTT_BUFFER
#define SIMPIOT_MQTT_BUFFER 2048
#endif

// Leituras guardadas até o próximo envio.
#ifndef SIMPIOT_BATCH_CAPACITY
#define SIMPIOT_BATCH_CAPACITY 32
#endif

// Intervalo mínimo entre envios de medição (o do plano gratuito).
#ifndef SIMPIOT_DEFAULT_MIN_INTERVAL_MS
#define SIMPIOT_DEFAULT_MIN_INTERVAL_MS 60000UL
#endif

#define SIMPIOT_VERSION "0.1.0"
