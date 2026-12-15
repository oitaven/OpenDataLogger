# OpenDataLogger 1.2.0 RC2a — Teste de estabilidade Wi-Fi

Base: RC2. Sem mudanças no GPT, D2/D3, FIFO, CSV, relógio ou adaptação.

## Alterações

- A aplicação deixa de invocar `wifiRecoveryService()` no `loop()` por predefinição (`ODL_WIFI_AUTO_RECOVERY=0`). Consequentemente **não** executa `server.end()` + `WiFi.begin()` autonomamente durante a operação. O arranque original `connectWiFi()` e o modo AP permanecem intactos.
- `/api/diagnostics` indica `wifiAutoRecovery=0` e conserva os contadores anteriores.
- O Serial Monitor anuncia a opção após ligação inicial STA. O modem WiFiS3 ainda poderá gerir internamente a ligação.
- Mensagem antiga sobre comando série `S` foi retirada, porque o diagnóstico SPI está desativado por predefinição.
- Identificação da versão uniformizada para RC2a, incluindo a página HTML e novos CSV.

## Limitação deliberada

Se houver uma perda real da rede STA, o servidor pode **não recuperar** sem reiniciar a placa. Isto é um ensaio A/B de diagnóstico, não uma correção definitiva do subsistema Wi-Fi. A aquisição GPT e gravação SD continuam locais mesmo sem acesso Web, desde que os seus contadores indiquem ausência de perdas.

Não usar como firmware final autónomo antes de comparar com RC2 e assegurar estratégia de recuperação verificável.
