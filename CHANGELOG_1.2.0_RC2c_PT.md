# OpenDataLogger 1.2.0 RC2c — sincronização temporal tolerante ao arranque

**Base:** RC2b (catálogo microSD por pedido). **Estado:** candidato experimental; ainda carece de compilação no Arduino IDE e validação física na UNO R4 WiFi.

## Problema observado

Após o Upload da RC2b, o primeiro arranque entrou em modo AP quando não conseguiu associar-se à rede dentro do prazo; no segundo arrancou em STA com IP e DHCP válidos, mas apresentou `NTP indisponivel; navegador pode definir hora`. A biblioteca WiFiS3 implementa `WiFi.getTime()` como consulta ao relógio do coprocessador, que pode não estar sincronizado no instante da primeira chamada.

## Correção focalizada

- A tentativa inicial por `WiFi.getTime()` mantém-se; se for rápida e sem hora, programam-se até quatro novas consultas: a primeira ~5 s depois, as seguintes espaçadas ~10 s, sem `delay()` na `loop()`.
- As consultas são feitas fora de GPT/ISR, com aquisição e gravação atendidas pelo ciclo principal; sem STA/IP válido não consomem o orçamento de retentativas.
- Se a primeira consulta, ou qualquer consulta posterior, já demorar mais de 1500 ms, suspendem-se as seguintes para não repetir operações potencialmente bloqueantes.
- Não existe um timeout preemptivo *dentro* de `WiFi.getTime()` na API usada; a temporização limita o número de chamadas, não interrompe uma chamada que já começou.
- Se Safari fornecer hora válida antes da nova consulta, o firmware mantém a âncora do Safari; evita reescrever a referência temporal durante um CSV.
- Em `/api/diagnostics`: `ntpQueries`, `ntpRetryDone`, `ntpLastQueryMs`, `ntpMaxQueryMs`. O campo `bootClockNtpOk` continua a referir apenas a tentativa de arranque.
- Em AP não há tentativa NTP; o Safari pode fornecer hora se ligado ao AP.

**Intencionalmente inalterado:** associação inicial e fallback AP; recuperação automática STA continua **desligada**; catálogo SD sob pedido, ficheiros, GPT, IRQ D2/D3, FIFO, CSV e aquisição adaptativa.

## Limitações

- A sincronização de hora não é garantida se o coprocessador não fornecer tempo; sem Safari ou RTC externo, a sessão pode começar sem data absoluta.
- Uma chamada síncrona individual a `WiFi.getTime()` continua a poder bloquear enquanto executa; os diagnósticos registam a duração para decidir sobre novos ensaios.
- O leitor SD pode falhar após Upload sem corte de alimentação, limitação pré-existente e não tratada nesta versão.
