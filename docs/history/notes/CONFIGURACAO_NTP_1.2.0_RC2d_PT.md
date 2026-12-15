# Configuração opcional do servidor NTP — OpenDataLogger 1.2.0 RC2d

A configuração é feita no ficheiro local **`arduino_secrets.h`**, o mesmo que já contém as credenciais Wi-Fi, e **não** é necessário editar `OpenDataLogger.ino`.

## Modo predefinido (sem alteração)

Se **não** houver uma definição `ODL_NTP_SERVER` em `arduino_secrets.h`, o firmware continua exatamente com o método validado na RC2c1: consulta `WiFi.getTime()` para obter a hora sincronizada pelo coprocessador ESP32-S3. Faz uma consulta no arranque e até quatro retentativas espaçadas, terminando quando o Safari fornece a hora.

Em `/api/diagnostics`, `ntpMode:1` identifica este modo.

## Usar um servidor NTP explícito

Acrescentar ao teu `arduino_secrets.h`:

```cpp
#define ODL_NTP_SERVER "pool.ntp.org"
```

Ou, caso tenhas um servidor NTP próprio na rede:

```cpp
#define ODL_NTP_SERVER "192.168.5.10" // EXEMPLO: substituir pelo IP real do servidor NTP
```

A compilação com esta definição escolhe **um cliente SNTP por UDP na porta 123**, independente de `WiFi.getTime()`. Esta definição **não altera** a configuração interna do servidor NTP do ESP32-S3. A receção é consultada no `loop()` em intervalos de 250 ms, durante uma janela máxima de 2,5 s por pedido, com até cinco pedidos espaçados. Não existe `delay()` para esperar pela resposta. As operações de abertura do socket e resolução DNS da biblioteca WiFiS3 ainda podem ser síncronas; se durarem mais de 1,5 s, o firmware não faz novas tentativas. Para reduzir a dependência de DNS, preferir um endereço IP se houver servidor NTP próprio.

Em `/api/diagnostics`, `ntpMode:2` identifica o modo configurado, com contadores adicionais `ntpUdpReplies`, `ntpUdpTimeouts`, `ntpUdpErrors`, `ntpUdpLastRoundtripMs`. Em `/api/status`, `clockSource:1` continua a significar uma hora obtida da rede (coprocessador ou SNTP UDP); `clockSource:2` indica hora fornecida pelo Safari. O relógio usa Unix UTC. A formatação local é feita no navegador.

**Para regressar ao comportamento predefinido**, comentar ou apagar a linha `#define ODL_NTP_SERVER ...` e compilar de novo.

**Nota:** `#define ODL_NTP_SERVER ""` não equivale a omitir a definição; para usar o modo predefinido, remover ou comentar o `#define`.

## Teste mínimo na UNO R4 WiFi

1. Guardar a versão RC2c1 e o teu `arduino_secrets.h`. Fazer Verify da RC2d com o Arduino IDE; em caso de dúvida, não fazer Upload.
2. Com um servidor específico configurado, abrir o Serial Monitor sem abrir o Safari. Após alguns segundos, procurar `NTP UDP: hora sincronizada na tentativa N`.
3. Confirmar em `/api/diagnostics` `ntpMode:2` e `ntpUdpReplies>=1`, e em `/api/status` `clockSource:1`. Verificar `queueDrops=0` e `skippedIrqPeriods=0`.
4. Se a hora não chegar, confirmar que o DNS resolve o nome escolhido e que a rede permite UDP/123 para esse servidor. Não repetir nem alterar o firmware precipitadamente; o Safari continua a ser a alternativa.

## Âmbito desta revisão

Não há alterações ao GPT, aos ISR D2/D3, às rotinas SD, à adaptação, à política de catálogo sob pedido ou à opção de reconexão automática STA (mantida desativada da RC2c1). A RC2d é experimental até passar Verify na ferramenta Arduino e ensaio real. Uma sessão iniciada antes da sincronização continua a guardar `uptime_ms` e recebe a âncora `# CLOCK` quando a hora se torna disponível.
