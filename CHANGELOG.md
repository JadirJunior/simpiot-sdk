# Changelog

Formato baseado em [Keep a Changelog](https://keepachangelog.com/pt-BR/1.1.0/). Versionamento [SemVer](https://semver.org/lang/pt-BR/): enquanto a versão for `0.x`, a API ainda pode mudar entre versões MINOR.

## [Não lançado]

## [0.1.0] - 2026-12-10

### Adicionado
- Perfil `self` com `measure()`, `setState()` e `onCommand()` com ACK automático.
- Storage plugável: NVS (padrão), LittleFS, SPIFFS e memória.
- Wi-Fi e MQTT sem bloquear o `loop()`, com TLS verificado (ISRG Root X1) ou inseguro.
- Envio das medições em lote, respeitando o intervalo mínimo do plano.
- Estado anunciado a cada conexão com o broker (ONLINE até o primeiro `setState()`), para o aparelho aparecer ligado mesmo antes de medir; `setAnnounceOnConnect(false)` desliga.

### Corrigido
- ACK com o `msgId` cortado em 63 caracteres: o id da plataforma tem 86 e a resposta não era reconhecida (o comando terminava em TIMEOUT). O campo agora guarda até 127, e um id maior gera erro no log.
