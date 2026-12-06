# Segurança

## Como reportar uma falha

Não abra issue pública para falhas de segurança. Reporte em particular pelo GitHub:

1. Abra a aba **Security** deste repositório.
2. Clique em **Report a vulnerability**.
3. Descreva o problema, como reproduzir e o impacto que você enxerga.

A resposta inicial chega em até 7 dias. Depois da correção, a falha é descrita no `CHANGELOG.md` e, se você quiser, com crédito a você.

## O que conta como falha

- Exposição das credenciais do dispositivo (`mqttClientId`, secret, Wi-Fi) pela biblioteca: em log, em mensagem enviada ou fora do storage escolhido.
- Conexão TLS que aceita um servidor não verificado no modo `TlsMode::Verified`.
- Comando ou payload que trave, reinicie ou corrompa a memória do dispositivo.

Problemas na plataforma SimpIoT (painel, API, broker) também podem ser reportados por aqui; eles seguem para a equipe responsável.

## Versões com suporte

Enquanto a biblioteca estiver na série `0.x`, só a versão mais recente recebe correções.
