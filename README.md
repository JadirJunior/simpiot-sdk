# SimpIoT SDK

Biblioteca para ESP32 (Arduino) que conecta o dispositivo à plataforma [SimpIoT](https://simpiot.com.br). Você informa as credenciais do painel, registra os comandos e chama `measure()`. Wi-Fi, TLS, reconexão, formato dos payloads e ACK ficam com a biblioteca.

> Em desenvolvimento: enquanto a versão for `0.x`, a API pode mudar. A versão atual e o que mudou em cada uma estão no [CHANGELOG](CHANGELOG.md).

## Uso mínimo

```cpp
#include <SimpIoT.h>

SimpIoT iot("MQTT_CLIENT_ID", "MQTT_SECRET");

void setup() {
  iot.onCommand("ligar_rele", [](SimpIoTCommand& cmd) {
    digitalWrite(5, cmd.getBool("on", true));
    cmd.ok("Relé acionado");
  });
  iot.begin("MinhaRede", "senhaWifi");
}

void loop() {
  iot.loop();
  iot.every(10000, [] { iot.measure("temperature", lerTemperatura()); });
}
```

- `measure(sensor, valor, canal = 1)`: `sensor` é a key da categoria no modelo de dispositivo. As leituras se acumulam e saem juntas, no máximo uma vez por intervalo do plano (60 s no gratuito, ajustável com `setMinInterval`). Cada leitura leva o próprio horário.
- `onCommand(nome, handler)`: o handler lê os parâmetros com `getInt`, `getFloat`, `getBool` e `getString`, sempre com valor padrão. `cmd.ok()` e `cmd.fail()` respondem o comando. Se o handler não chamar nenhum dos dois, a resposta é `COMPLETED`. Comando sem handler recebe `FAILED` na hora.
- `setState(SimpIoTState::Maintenance)`: declara MEASURING, ERROR ou MAINTENANCE (ou volta a ONLINE). A cada conexão com o broker, a lib publica o estado atual, ONLINE até o primeiro `setState`, então o aparelho aparece ligado no painel mesmo antes de medir. O OFFLINE é gerado pela plataforma quando a conexão cai. Para desligar o anúncio, `setAnnounceOnConnect(false)`.
- `onStatus(handler)`: eventos de conexão para mostrar num display ou LED.
- `setLogger(Serial)`: log em português, com o que fazer em cada problema.

## Instalação

Dependências: PubSubClient e ArduinoJson 7. Pelo Gerenciador de Bibliotecas e pelo PlatformIO, elas vêm junto.

- **Arduino IDE:** no Gerenciador de Bibliotecas, busque "SimpIoT".
- **PlatformIO:** no `platformio.ini`:
  ```ini
  lib_deps = simpiot/SimpIoT@^0.1.0
  ```
  O `^0.1.0` aceita correções (`0.1.x`) com `pio pkg update`; troque o número para mudar de versão.
- **Direto do GitHub:**
  - PlatformIO: `lib_deps = https://github.com/JadirJunior/simpiot-sdk.git#v0.1.0` (a tag fixa a versão).
  - Arduino IDE: baixe o ZIP da [página de releases](https://github.com/JadirJunior/simpiot-sdk/releases) e use *Sketch → Incluir Biblioteca → Adicionar biblioteca .ZIP*. Nesse caso, instale PubSubClient e ArduinoJson pelo Gerenciador de Bibliotecas.

Para lançar uma versão nova, veja [RELEASING.md](RELEASING.md).

## Peças trocáveis

A classe `SimpIoT` usa NVS, Wi-Fi, MQTT e NTP. Cada peça é uma interface, e você pode montar a sua combinação:

| Interface | Implementações |
|---|---|
| `Storage` | `NvsStorage` (padrão), `LittleFsStorage`, `SpiffsStorage`, `MemoryStorage` |
| `Connection` | `WiFiConnection` |
| `Channel` | `MqttChannel` (TLS verificado ou `TlsMode::Insecure`) |

Veja `examples/CustomStorage`.

## Segurança

- **Credenciais:** use `secrets.h` (fora do git) para Wi-Fi e credenciais. Se um secret for parar num repositório, gere outro no painel.
- **TLS:** o padrão verifica o certificado do broker com a ISRG Root X1 embutida e espera o relógio sincronizar por NTP. `TlsMode::Insecure` mantém a conexão cifrada, mas não confirma o servidor; use só em desenvolvimento.

## Desenvolvimento

```
pio run                     # compila o exemplo BasicSelf para ESP32
pio run -t upload           # grava na placa
pio device monitor          # serial em 115200
pio test -e native          # testes do protocolo no PC
```

O ambiente `esp32dev` da raiz é o padrão também para o IntelliSense do VS Code. Se o editor acusar `cannot open source file "ArduinoJson.h"`, rode `pio project init --ide vscode` (ou "PlatformIO: Rebuild IntelliSense Index").

## Problemas e contribuições

Bugs, dúvidas e pedidos de placa nova vão nas [issues](https://github.com/JadirJunior/simpiot-sdk/issues). Falhas de segurança **não** vão em issue pública: veja o [SECURITY.md](SECURITY.md).

## Licença

MIT.
