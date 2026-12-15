# OpenDataLogger 1.2.0-rc2i-fix3 TEST — revisão Wi-Fi

O utilizador observou que a rede primária `RedePrincipal`, anteriormente estável, passou a falhar ocasionalmente no arranque, terminando em AP 192.168.4.1.

## Alterações

- Preserva a captura GPT, FIFO 128, NTP UDP, histórico e alterações da FIX2.
- Mede e regista o resultado e a duração de cada `WiFi.begin()` no Serial. O chamado `WiFi.begin()` é potencialmente bloqueante em WiFiS3: a anterior espera adicional de 8 segundos após esta chamada foi reduzida a uma espera máxima de 1,5 s **apenas** se o estado for `WL_IDLE_STATUS`.
- Dá prioridade à rede 0, tentando-a duas vezes antes da rede 1. Em caso de falha, faz `WiFi.end()`, drena a FIFO, dá 300 ms ao módulo e reinicia a tentativa. Sem alterações às credenciais da EEPROM.
- O AP continua disponível quando nenhuma rede liga, mas deixa de ser um beco sem saída: tenta regressar à rede primária a cada 120 s, desde que não haja pedidos HTTP recentes (30 s) nem download SD activo. Durante essa tentativa o acesso via AP poderá interromper-se durante alguns segundos; na falha, o AP é reaberto.
- Novos campos em `/api/diagnostics`: `wifiBootAttempts`, `wifiBootLastStatus`, `wifiBootLastBeginMs` (milissegundos), `wifiApAutoRecovery`, `wifiApRetryAttempts`, `wifiApRecoveries`.
- Mantém `ODL_WIFI_AUTO_RECOVERY=0`, isto é, a recuperação automática de ligações STA já estabelecidas continua desactivada. Recuperação do modo AP é um comportamento distinto.

## Limitações

- O código `connectWiFi()` entre rc2d e FIX2 era praticamente igual: **a causa de raiz das falhas recentes não foi comprovada**. Esta revisão melhora a recuperação e os diagnósticos, não garante que o ESP32-S3 aceite todas as ligações.
- As chamadas WiFiS3 continuam potencialmente bloqueantes; monitorizar `queueDropsBoot`/`queueDropsRuntime` após ensaio.
- A transferência CSV continua a 6–8 KB/s; sem alterações nesta revisão.
- Compilação em ambiente Arduino/Renesas e validação física ainda pendentes.
